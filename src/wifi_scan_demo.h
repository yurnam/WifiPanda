#pragma once
#ifndef WIFI_SCAN_DEMO_H
#define WIFI_SCAN_DEMO_H

#include <Arduino.h>
#include <WiFi.h>
#include <lvgl.h>
#include "pt/pt_display.h"

// Maximum number of APs to store and display
#define MAX_AP_COUNT 32
#define REFRESH_INTERVAL_MS 5000  // Scan every 5 seconds

// WiFi scan result storage
typedef struct {
    char ssid[33];       // SSID (32 chars + null)
    int8_t rssi;         // Signal strength in dBm
    uint16_t channel;    // WiFi channel
    uint8_t bssid[6];    // BSSID (MAC address)
    bool secured;        // Is the AP encrypted?
} ap_info_t;

static ap_info_t ap_list[MAX_AP_COUNT];
static int ap_count = 0;
static unsigned long last_scan_time = 0;
static bool scanning = false;

// LVGL UI objects
static lv_obj_t *scan_label = NULL;
static lv_obj_t *ap_list_container = NULL;
static lv_obj_t *refresh_button = NULL;
static lv_obj_t *btn_label = NULL;
static bool auto_refresh = true;

// Perform WiFi scan
static void start_wifi_scan() {
    // Disconnect from current network to allow scanning
    WiFi.disconnect(true, true);
    WiFi.mode(WIFI_STA);
    
    int results = WiFi.scanNetworks();
    Serial.printf("Started WiFi scan: %d\n", results);
    
    if (results >= 0) {
        scanning = true;
        last_scan_time = millis();
    } else {
        Serial.println("Failed to start scan");
    }
}

// Process completed WiFi scan
static void process_wifi_scan() {
    int results = WiFi.scanComplete();
    
    if (results >= 0) {
        // Scan is complete
        scanning = false;
        
        ap_count = 0;
        int found = std::min(results, MAX_AP_COUNT);
        
        for (int i = 0; i < found; i++) {
            strncpy(ap_list[ap_count].ssid, WiFi.SSID(i).c_str(), 32);
            ap_list[ap_count].ssid[32] = '\0';
            ap_list[ap_count].rssi = WiFi.RSSI(i);
            ap_list[ap_count].channel = WiFi.channel(i);
            WiFi.BSSIDstr(i).toCharArray((char*)ap_list[ap_count].bssid, 17);
            
            // Check encryption type - WL_encType_t enum values: OPEN(2), WEP(3), TKIP(4), CCMP(5), TKIP+CCMP(6)
            uint8_t enc = WiFi.encryptionType(i);
            ap_list[ap_count].secured = (enc != 2); // Not OPEN = secured
            
            ap_count++;
        }
        
        Serial.printf("Found %d networks\n", ap_count);
        
        // Clear scan results for next scan
        WiFi.scanDelete();
        
        last_scan_time = millis();
    }
}

// Create a single AP entry row in the list
static void create_ap_entry(lv_obj_t *parent, const ap_info_t *ap) {
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, LV_PCT(100), 48);
    lv_obj_set_style_bg_color(row, lv_color_hex(0x2A2A2A), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(row, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(row, lv_color_hex(0x444444), LV_PART_MAIN);
    lv_obj_set_style_radius(row, 6, LV_PART_MAIN);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    
    // WiFi icon (W)
    lv_obj_t *wifi_icon = lv_label_create(row);
    lv_label_set_text(wifi_icon, "W ");
    lv_obj_set_style_text_color(wifi_icon, lv_color_hex(0x4CAF50), LV_PART_MAIN);
    lv_obj_set_flex_grow(wifi_icon, 0);
    
    // SSID (truncated if too long)
    char ssid_display[21] = {0};
    strncpy(ssid_display, ap->ssid, 20);
    if (strlen(ap->ssid) > 20) {
        strcat(ssid_display, ".");
    }
    
    lv_obj_t *ssid_label = lv_label_create(row);
    lv_label_set_text(ssid_label, ssid_display);
    lv_obj_set_style_text_color(ssid_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_flex_grow(ssid_label, 2);
    
    // Security icon (L for locked)
    lv_obj_t *sec_icon = lv_label_create(row);
    lv_label_set_text(sec_icon, ap->secured ? "L" : "");
    lv_obj_set_style_text_color(sec_icon, ap->secured ? lv_color_hex(0xFFFF00) : lv_color_hex(0x666666), LV_PART_MAIN);
    lv_obj_set_flex_grow(sec_icon, 0);
    
    // RSSI value with bars
    char rssi_text[24] = {0};
    if (ap->rssi >= -50) {
        snprintf(rssi_text, sizeof(rssi_text), "|||| %d", ap->rssi);
    } else if (ap->rssi >= -60) {
        snprintf(rssi_text, sizeof(rssi_text), "|||%d", ap->rssi);
    } else if (ap->rssi >= -70) {
        snprintf(rssi_text, sizeof(rssi_text), "|| %d", ap->rssi);
    } else if (ap->rssi >= -80) {
        snprintf(rssi_text, sizeof(rssi_text), "| %d", ap->rssi);
    } else {
        snprintf(rssi_text, sizeof(rssi_text), "%d dBm", ap->rssi);
    }
    
    lv_obj_t *rssi_label = lv_label_create(row);
    lv_label_set_text(rssi_label, rssi_text);
    lv_obj_set_style_text_color(rssi_label, lv_color_hex(0xAAAAAA), LV_PART_MAIN);
    lv_obj_set_flex_grow(rssi_label, 1);
    
    // Channel
    char channel_text[16] = {0};
    snprintf(channel_text, sizeof(channel_text), "Ch:%d", ap->channel);
    lv_obj_t *ch_label = lv_label_create(row);
    lv_label_set_text(ch_label, channel_text);
    lv_obj_set_style_text_color(ch_label, lv_color_hex(0x888888), LV_PART_MAIN);
    lv_obj_set_flex_grow(ch_label, 1);
}

// Clear the AP list display
static void clear_ap_list() {
    if (ap_list_container != NULL) {
        while (lv_obj_get_child_count(ap_list_container) > 0) {
            lv_obj_del(lv_obj_get_child(ap_list_container, 0));
        }
    }
}

// Update the display with scanned APs
static void update_ap_display() {
    // Sort APs by RSSI (strongest first)
    for (int i = 0; i < ap_count - 1; i++) {
        for (int j = i + 1; j < ap_count; j++) {
            if (ap_list[j].rssi > ap_list[i].rssi) {
                ap_info_t temp = ap_list[i];
                ap_list[i] = ap_list[j];
                ap_list[j] = temp;
            }
        }
    }
    
    // Limit to max displayed items (keep list performant)
    int display_count = ap_count < 20 ? ap_count : 20;
    
    clear_ap_list();
    
    // Create entries for each AP
    for (int i = 0; i < display_count; i++) {
        create_ap_entry(ap_list_container, &ap_list[i]);
    }
    
    // Update summary label
    char summary[64] = {0};
    snprintf(summary, sizeof(summary), "WiFi Networks: %d found (showing top %d)", 
             ap_count, display_count);
    lv_label_set_text(scan_label, summary);
}

// Callback for manual refresh button
static void refresh_button_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        Serial.println("Manual scan triggered");
        start_wifi_scan();
        auto_refresh = false;
    }
}

// Create the WiFi scanner UI - IMMEDIATELY SHOWS LOADING SCREEN
void pt_wifi_scan_demo_create() {
    // Main screen background with visible color
    lv_obj_t *scr = lv_scr_act();
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x1A1A2E), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);
    
    // Use flexbox for layout
    lv_obj_set_flex_flow(scr, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_grow(scr, 1);
    lv_obj_set_style_pad_all(scr, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_row(scr, 5, LV_PART_MAIN);
    
    // Header label - IMMEDIATELY VISIBLE
    scan_label = lv_label_create(scr);
    lv_label_set_text(scan_label, "WiFi Scanner\nScanning for networks...");
    lv_obj_set_style_text_color(scan_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_flex_grow(scan_label, 0);
    
    // Loading animation (simple text)
    lv_obj_t *loading_label = lv_label_create(scr);
    lv_label_set_text(loading_label, "Finding nearby networks...");
    lv_obj_set_style_text_color(loading_label, lv_color_hex(0x4CAF50), LV_PART_MAIN);
    lv_obj_align(loading_label, LV_ALIGN_CENTER, 0, -30);
    
    // Container for AP list (scrollable)
    ap_list_container = lv_obj_create(scr);
    lv_obj_set_size(ap_list_container, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(ap_list_container, 1);
    lv_obj_set_style_bg_color(ap_list_container, lv_color_hex(0x16213E), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(ap_list_container, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(ap_list_container, 8, LV_PART_MAIN);
    lv_obj_set_scroll_dir(ap_list_container, LV_DIR_VER);
    lv_obj_set_flex_flow(ap_list_container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ap_list_container, LV_FLEX_ALIGN_START, 
                         LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(ap_list_container, 4, LV_PART_MAIN);
    lv_obj_set_style_pad_row(ap_list_container, 2, LV_PART_MAIN);
    
    // Footer with refresh button
    lv_obj_t *footer = lv_obj_create(scr);
    lv_obj_set_size(footer, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(footer, lv_color_hex(0x0F3460), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(footer, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(footer, 8, LV_PART_MAIN);
    lv_obj_set_flex_grow(footer, 0);
    
    // Refresh button - IMMEDIATELY VISIBLE
    refresh_button = lv_btn_create(footer);
    lv_obj_set_size(refresh_button, 120, 40);
    lv_obj_align(refresh_button, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_event_cb(refresh_button, refresh_button_event_cb, LV_EVENT_CLICKED, NULL);
    
    btn_label = lv_label_create(refresh_button);
    lv_label_set_text(btn_label, "Scan");
    lv_obj_center(btn_label);
    
    // Force immediate redraw
    lv_obj_invalidate(scr);
    
    // Start initial scan immediately
    start_wifi_scan();
}

// Update function to call from main loop
void pt_wifi_scan_demo_update() {
    unsigned long current_time = millis();
    
    // Check for completed scan
    if (scanning) {
        process_wifi_scan();
        
        // When results are ready, update display
        if (ap_count > 0) {
            Serial.printf("Updating display with %d networks\n", ap_count);
            update_ap_display();
            lv_label_set_text(btn_label, "Refresh");
        } else {
            lv_label_set_text(btn_label, "Scanning...");
        }
    }
    
    // Handle auto-refresh
    if (auto_refresh && !scanning && ap_count > 0 && (current_time - last_scan_time > REFRESH_INTERVAL_MS)) {
        Serial.printf("Auto-refresh at %ld ms\n", current_time);
        start_wifi_scan();
    }
}

#endif // WIFI_SCAN_DEMO_H
