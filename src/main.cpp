#include "pt/pt_display.h"
#include <Wire.h>
#include <WiFi.h>
#include <cstring>
#include <cstdlib>

#define MAX_SSID_GROUPS 25
#define MAX_APS_PER_GROUP 10

typedef struct {
    int8_t rssi;
    uint16_t channel;
    uint8_t encryption;
    uint8_t bssid[6];
} ap_entry_t;

typedef struct {
    char ssid[33];
    ap_entry_t aps[MAX_APS_PER_GROUP];
    int ap_count;
} ssid_group_t;

static ssid_group_t groups[MAX_SSID_GROUPS];
static int group_count = 0;
static bool scan_done = false;
static bool ui_shown = false;
static lv_obj_t *title_label = NULL;
static lv_obj_t *status_label = NULL;
static lv_obj_t *content_area = NULL;
static lv_obj_t *detail_card = NULL;

// Global variables to pass state through callbacks
static int g_back_group = 0;

// Forward declarations  
void show_ap_list_for_group(int g_idx);
void show_ap_details(int g_idx, int a_idx);
void create_ui(void);

static void close_pressed(lv_event_t* e) {
    Serial.println("Close button pressed");
    if (detail_card) {
        lv_obj_del(detail_card);
        detail_card = NULL;
    }
    create_ui();
}

static void ap_list_pressed(lv_event_t* e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    
    int* code_ptr = (int*)lv_obj_get_user_data((lv_obj_t*)lv_event_get_target(e));
    int idx_code = *code_ptr;
    int g_idx = idx_code >> 4;
    int a_idx = idx_code & 0xF;
    
    show_ap_details(g_idx, a_idx);
}

static void back_pressed(lv_event_t* e) {
    if (detail_card) {
        lv_obj_del(detail_card);
        detail_card = NULL;
    }
    show_ap_list_for_group(g_back_group);
}

void wifi_scan_start() {
    WiFi.disconnect(true);
    delay(50);
    WiFi.mode(WIFI_STA);
    delay(20);
    
    scan_done = false;
    ui_shown = false;
    
    if (status_label) {
        lv_label_set_text(status_label, "Scanning...");
    }
    
    WiFi.scanNetworks(false);
}

void wifi_scan_process() {
    int n = WiFi.scanComplete();
    if (n >= 0 && !scan_done) {
        scan_done = true;
        
        memset(groups, 0, sizeof(groups));
        group_count = 0;
        
        Serial.printf("Found %d networks\n", n);
        
        for (int i = 0; i < n && group_count < MAX_SSID_GROUPS; i++) {
            const char* ssid_cstr = WiFi.SSID(i).c_str();
            if (!ssid_cstr || strlen(ssid_cstr) == 0) continue;
            
            int existing_group = -1;
            for (int g = 0; g < group_count; g++) {
                if (strcmp(groups[g].ssid, ssid_cstr) == 0) {
                    existing_group = g;
                    break;
                }
            }
            
            if (existing_group >= 0 && groups[existing_group].ap_count < MAX_APS_PER_GROUP) {
                int ap_idx = groups[existing_group].ap_count;
                const uint8_t* bssid_ptr = WiFi.BSSID(i);
                if (bssid_ptr) memcpy(groups[existing_group].aps[ap_idx].bssid, bssid_ptr, 6);
                groups[existing_group].aps[ap_idx].rssi = WiFi.RSSI(i);
                groups[existing_group].aps[ap_idx].channel = WiFi.channel(i);
                groups[existing_group].aps[ap_idx].encryption = (uint8_t)WiFi.encryptionType(i);
                groups[existing_group].ap_count++;
            } else if (group_count < MAX_SSID_GROUPS) {
                strncpy(groups[group_count].ssid, ssid_cstr, 32);
                groups[group_count].ssid[32] = '\0';
                
                const uint8_t* bssid_ptr = WiFi.BSSID(i);
                if (bssid_ptr) memcpy(groups[group_count].aps[0].bssid, bssid_ptr, 6);
                groups[group_count].aps[0].rssi = WiFi.RSSI(i);
                groups[group_count].aps[0].channel = WiFi.channel(i);
                groups[group_count].aps[0].encryption = (uint8_t)WiFi.encryptionType(i);
                groups[group_count].ap_count = 1;
                group_count++;
            }
        }
        
        Serial.printf("Created %d SSID groups\n", group_count);
    }
}

void update_title() {
    char buf[50];
    snprintf(buf, sizeof(buf), "WiFi Scanner (%d networks)", group_count);
    if (title_label) {
        lv_label_set_text(title_label, buf);
    }
}

void show_ap_list_for_group(int g_idx) {
    if (g_idx < 0 || g_idx >= group_count) return;
    
    const ssid_group_t* grp = &groups[g_idx];
    
    Serial.printf(">>> Showing APs for group %d: %s (%d APs)\n", g_idx, grp->ssid, grp->ap_count);
    
    if (detail_card) {
        lv_obj_del(detail_card);
        detail_card = NULL;
    }
    
    lv_obj_t* overlay = lv_layer_top();
    
    detail_card = lv_obj_create(overlay);
    lv_obj_set_size(detail_card, 320, 260);
    lv_obj_align(detail_card, LV_ALIGN_CENTER, 0, -20);
    
    lv_obj_set_style_bg_color(detail_card, lv_color_hex(0x1e1e2e), 0);
    lv_obj_set_style_bg_opa(detail_card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(detail_card, 12, 0);
    lv_obj_set_style_border_width(detail_card, 0, 0);
    lv_obj_set_style_pad_all(detail_card, 15, 0);
    lv_obj_set_flex_flow(detail_card, LV_FLEX_FLOW_COLUMN);
    
    // Close button
    lv_obj_t* close_btn = lv_btn_create(detail_card);
    lv_obj_set_size(close_btn, 36, 36);
    lv_obj_set_style_bg_color(close_btn, lv_color_hex(0xff4757), 0);
    lv_obj_set_style_radius(close_btn, 18, 0);
    lv_obj_set_style_border_width(close_btn, 0, 0);
    lv_obj_align(close_btn, LV_ALIGN_TOP_RIGHT, -5, 5);
    
    lv_obj_t* close_lbl = lv_label_create(close_btn);
    lv_label_set_text(close_lbl, "X");
    lv_obj_center(close_lbl);
    lv_obj_set_style_text_color(close_lbl, lv_color_hex(0xffffff), 0);
    lv_obj_add_event_cb(close_btn, close_pressed, LV_EVENT_CLICKED, NULL);
    
    // Group title showing SSID and count
    lv_obj_t* grp_title = lv_label_create(detail_card);
    char title_buf[60];
    snprintf(title_buf, sizeof(title_buf), "%s (%d AP)", grp->ssid, grp->ap_count);
    lv_label_set_text(grp_title, title_buf);
    lv_obj_set_style_text_color(grp_title, lv_color_hex(0x81ecec), 0);
    
    // AP list area
    lv_obj_t* ap_list = lv_obj_create(detail_card);
    lv_obj_set_size(ap_list, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(ap_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_bg_opa(ap_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ap_list, 0, 0);
    
    // Store indices for this group's APs
    static int ap_indices[MAX_APS_PER_GROUP];
    
    for (int a = 0; a < grp->ap_count; a++) {
        lv_obj_t* ap_btn = lv_btn_create(ap_list);
        lv_obj_set_width(ap_btn, LV_PCT(100));
        lv_obj_set_height(ap_btn, 42);
        
        lv_obj_set_style_bg_color(ap_btn, lv_color_hex(0x3d455a), 0);
        lv_obj_set_style_radius(ap_btn, 6, 0);
        lv_obj_set_flex_flow(ap_btn, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(ap_btn, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_SPACE_BETWEEN);
        
        // BSSID label (last 3 bytes as short format)
        char bssid_short[20];
        snprintf(bssid_short, sizeof(bssid_short), ":%02X:%02X:%02X",
                 grp->aps[a].bssid[3], grp->aps[a].bssid[4], grp->aps[a].bssid[5]);
        
        lv_obj_t* bssid_lbl = lv_label_create(ap_btn);
        lv_label_set_text(bssid_lbl, bssid_short);
        lv_obj_set_style_text_color(bssid_lbl, lv_color_hex(0xffffff), 0);
        
        // Signal indicator
        int rssi = (int)grp->aps[a].rssi;
        const char* bars = "| ";
        if (rssi >= -50) bars = "|||";
        else if (rssi >= -65) bars = "|| ";
        else if (rssi >= -80) bars = "|  ";
        
        lv_obj_t* sig_lbl = lv_label_create(ap_btn);
        lv_label_set_text(sig_lbl, bars);
        lv_obj_set_style_text_color(sig_lbl, lv_color_hex(0x10b981), 0);
        
        // Store both group and ap index encoded in a single int
        int idx_code = (g_idx << 4) | a;
        ap_indices[a] = idx_code;
        lv_obj_set_user_data(ap_btn, &ap_indices[a]);
    }
    
    // Add the event handler to all buttons in ap_list
    for (int a = 0; a < grp->ap_count; a++) {
        lv_obj_t* btn = lv_obj_get_child(ap_list, a);
        if (btn) lv_obj_add_event_cb(btn, ap_list_pressed, LV_EVENT_CLICKED, NULL);
    }
}

void show_ap_details(int g_idx, int a_idx) {
    const ssid_group_t* grp = &groups[g_idx];
    const ap_entry_t* ap = &grp->aps[a_idx];
    
    Serial.printf(">>> AP Details: %s - ", grp->ssid);
    Serial.printf("Ch%d RSSI:%d Enc:%d\n", (int)ap->channel, (int)ap->rssi, (int)ap->encryption);
    
    if (detail_card) {
        lv_obj_del(detail_card);
        detail_card = NULL;
    }
    
    lv_obj_t* overlay = lv_layer_top();
    
    detail_card = lv_obj_create(overlay);
    lv_obj_set_size(detail_card, 320, 280);
    lv_obj_align(detail_card, LV_ALIGN_CENTER, 0, -40);
    
    lv_obj_set_style_bg_color(detail_card, lv_color_hex(0x1e1e2e), 0);
    lv_obj_set_style_bg_opa(detail_card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(detail_card, 12, 0);
    lv_obj_set_style_border_width(detail_card, 0, 0);
    lv_obj_set_style_pad_all(detail_card, 20, 0);
    lv_obj_set_flex_flow(detail_card, LV_FLEX_FLOW_COLUMN);
    
    // Close button
    lv_obj_t* close_btn = lv_btn_create(detail_card);
    lv_obj_set_size(close_btn, 36, 36);
    lv_obj_set_style_bg_color(close_btn, lv_color_hex(0xff4757), 0);
    lv_obj_set_style_radius(close_btn, 18, 0);
    lv_obj_set_style_border_width(close_btn, 0, 0);
    lv_obj_align(close_btn, LV_ALIGN_TOP_RIGHT, -5, 5);
    
    lv_obj_t* close_lbl = lv_label_create(close_btn);
    lv_label_set_text(close_lbl, "X");
    lv_obj_center(close_lbl);
    lv_obj_set_style_text_color(close_lbl, lv_color_hex(0xffffff), 0);
    lv_obj_add_event_cb(close_btn, close_pressed, LV_EVENT_CLICKED, NULL);
    
    // SSID title
    lv_obj_t* ssid_lbl = lv_label_create(detail_card);
    lv_label_set_text(ssid_lbl, grp->ssid);
    lv_obj_set_style_text_color(ssid_lbl, lv_color_hex(0x81ecec), 0);
    
    // Back button to AP list
    g_back_group = g_idx;
    
    lv_obj_t* back_btn = lv_btn_create(detail_card);
    char back_text[40];
    snprintf(back_text, sizeof(back_text), "< Back to %d APs", grp->ap_count);
    lv_label_set_text(lv_label_create(back_btn), back_text);
    lv_obj_center(lv_label_create(back_btn));
    
    lv_obj_add_event_cb(back_btn, back_pressed, LV_EVENT_CLICKED, NULL);
    
    // Signal strength
    int rssi = (int)ap->rssi;
    const char* bars = "____";
    if (rssi >= -50) { bars = "||||"; }
    else if (rssi >= -65) { bars = "|||_"; }
    else if (rssi >= -80) { bars = "||__"; }
    
    lv_obj_t* rssi_lbl = lv_label_create(detail_card);
    char rssi_str[30];
    snprintf(rssi_str, sizeof(rssi_str), "%s %d dBm", bars, rssi);
    lv_label_set_text(rssi_lbl, rssi_str);
    lv_obj_set_style_text_color(rssi_lbl, lv_color_hex(0xfab1a0), 0);
    
    // Encryption type
    const char* enc = "Open";
    switch (ap->encryption) {
        case WIFI_AUTH_WEP: enc = "WEP"; break;
        case WIFI_AUTH_WPA_PSK: enc = "WPA"; break;
        case WIFI_AUTH_WPA2_PSK: enc = "WPA2"; break;
        case WIFI_AUTH_WPA_WPA2_PSK: enc = "WPA/WPA2"; break;
        case WIFI_AUTH_WPA3_PSK: enc = "WPA3"; break;
    }
    
    lv_obj_t* enc_lbl = lv_label_create(detail_card);
    lv_label_set_text(enc_lbl, enc);
    lv_obj_set_style_text_color(enc_lbl, lv_color_hex(0xdfe6e9), 0);
    
    // Channel number
    lv_obj_t* chan_lbl = lv_label_create(detail_card);
    char chan[20];
    snprintf(chan, sizeof(chan), "Channel: %d", (int)ap->channel);
    lv_label_set_text(chan_lbl, chan);
    lv_obj_set_style_text_color(chan_lbl, lv_color_hex(0xdfe6e9), 0);
    
    // Full BSSID
    lv_obj_t* bssid_lbl = lv_label_create(detail_card);
    char bssid[40];
    snprintf(bssid, sizeof(bssid), "%02X:%02X:%02X:%02X:%02X:%02X",
             ap->bssid[0], ap->bssid[1], ap->bssid[2],
             ap->bssid[3], ap->bssid[4], ap->bssid[5]);
    lv_label_set_text(bssid_lbl, bssid);
    lv_obj_set_style_text_color(bssid_lbl, lv_color_hex(0x6272a4), 0);
}

static void group_clicked(lv_event_t* e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    
    int* code_ptr = (int*)lv_obj_get_user_data((lv_obj_t*)lv_event_get_target(e));
    int g_idx = *code_ptr;
    
    Serial.printf(">>> GROUP TAP: index=%d\n", g_idx);
    
    show_ap_list_for_group(g_idx);
}

void refresh_ssid_list() {
    if (!content_area || group_count == 0) return;
    
    while (lv_obj_get_child_count(content_area) > 0) {
        lv_obj_del(lv_obj_get_child(content_area, 0));
    }
    
    Serial.printf("Building list for %d SSID groups\n", group_count);
    
    // Sort groups by signal strength (best AP in each group)
    int sorted[MAX_SSID_GROUPS];
    for (int i = 0; i < group_count; i++) {
        sorted[i] = i;
    }
    
    // Simple bubble sort by best RSSI
    for (int i = 0; i < group_count - 1; i++) {
        for (int j = 0; j < group_count - i - 1; j++) {
            int best_rssi_a = groups[sorted[j]].aps[0].rssi;
            int best_rssi_b = groups[sorted[j+1]].aps[0].rssi;
            
            for (int k = 0; k < groups[sorted[j]].ap_count; k++) {
                if (groups[sorted[j]].aps[k].rssi > best_rssi_a) best_rssi_a = groups[sorted[j]].aps[k].rssi;
            }
            for (int k = 0; k < groups[sorted[j+1]].ap_count; k++) {
                if (groups[sorted[j+1]].aps[k].rssi > best_rssi_b) best_rssi_b = groups[sorted[j+1]].aps[k].rssi;
            }
            
            if (best_rssi_a < best_rssi_b) {
                int tmp = sorted[j];
                sorted[j] = sorted[j+1];
                sorted[j+1] = tmp;
            }
        }
    }
    
    for (int i = 0; i < group_count; i++) {
        int g_idx = sorted[i];
        const ssid_group_t* grp = &groups[g_idx];
        
        // Find best signal for this group
        int best_rssi = -100;
        for (int a = 0; a < grp->ap_count; a++) {
            if (grp->aps[a].rssi > best_rssi) best_rssi = grp->aps[a].rssi;
        }
        
        lv_obj_t* btn = lv_btn_create(content_area);
        lv_obj_set_width(btn, LV_PCT(100));
        lv_obj_set_height(btn, 52);
        
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x2d3748), 0);
        lv_obj_set_style_radius(btn, 8, 0);
        lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_SPACE_BETWEEN);
        
        lv_obj_t* ssid_lbl = lv_label_create(btn);
        lv_label_set_text(ssid_lbl, grp->ssid);
        lv_obj_set_style_text_color(ssid_lbl, lv_color_hex(0xffffff), 0);
        
        // Group count indicator
        char grp_info[30];
        if (grp->ap_count > 1) {
            snprintf(grp_info, sizeof(grp_info), "(%d AP)", grp->ap_count);
        } else {
            strcpy(grp_info, "");
        }
        
        lv_obj_t* count_lbl = lv_label_create(btn);
        lv_label_set_text(count_lbl, grp_info);
        lv_obj_set_style_text_color(count_lbl, lv_color_hex(0x4ade80), 0);
        
        // Signal indicator
        const char* bars = "| ";
        if (best_rssi >= -50) bars = "|||";
        else if (best_rssi >= -65) bars = "|| ";
        else if (best_rssi >= -80) bars = "|  ";
        
        lv_obj_t* sig_lbl = lv_label_create(btn);
        lv_label_set_text(sig_lbl, bars);
        lv_obj_set_style_text_color(sig_lbl, lv_color_hex(0x10b981), 0);
        
        static int grp_idx_storage[MAX_SSID_GROUPS];
        grp_idx_storage[i] = g_idx;
        lv_obj_set_user_data(btn, &grp_idx_storage[i]);
        
        lv_obj_add_event_cb(btn, group_clicked, LV_EVENT_CLICKED, NULL);
        
        Serial.printf("  Group %d: %s (%d AP)\n", i, grp->ssid, grp->ap_count);
    }
}

void create_ui(void) {
    if (detail_card != NULL) return;
    
    lv_obj_t* scr = lv_scr_act();
    
    while (lv_obj_get_child_count(scr) > 0) {
        lv_obj_del(lv_obj_get_child(scr, 0));
    }
    
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x1e293b), 0);
    lv_obj_set_flex_flow(scr, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(scr, 8, 0);
    
    title_label = lv_label_create(scr);
    lv_label_set_text(title_label, "WiFi Scanner");
    lv_obj_set_style_text_color(title_label, lv_color_hex(0xffffff), 0);
    
    status_label = lv_label_create(scr);
    lv_label_set_text(status_label, "Scanning...");
    lv_obj_set_style_text_color(status_label, lv_color_hex(0x4ade80), 0);
    
    content_area = lv_obj_create(scr);
    lv_obj_set_width(content_area, LV_PCT(100));
    lv_obj_set_height(content_area, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(content_area, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_bg_opa(content_area, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(content_area, 0, 0);
}

void setup() {
    Serial.begin(115200);
    delay(2000);
    
    Serial.println("WiFi Scanner v5 - Grouped SSIDs Starting...");
    
    pt_setup_display();
    create_ui();
    
    wifi_scan_start();
}

void loop() {
    lv_tick_inc(15);
    pt_loop_display();
    
    wifi_scan_process();
    
    if (scan_done && group_count > 0 && !ui_shown) {
        refresh_ssid_list();
        update_title();
        
        if (status_label) {
            lv_label_set_text(status_label, "Tap SSID for details");
        }
        
        ui_shown = true;
    }
    
    static unsigned long last_scan = 0;
    if (scan_done && ui_shown && !detail_card && millis() - last_scan > 8000) {
        wifi_scan_start();
        last_scan = millis();
    }
    
    delay(15);
}
