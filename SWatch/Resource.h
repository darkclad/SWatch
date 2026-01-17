// Resource.h - Resource identifiers for SWatch

#pragma once

// Icons
#define IDI_SWATCH                      100
#define IDI_SWATCH_SMALL                101

// Menus
#define IDR_MAINMENU                    200
#define IDR_TRAYMENU                    201

// Menu commands
#define ID_FILE_EXIT                    1001
#define ID_VIEW_ALWAYSONTOP             1002
#define ID_VIEW_SETTINGS                1003
#define ID_VIEW_LOCATION                1004
#define ID_FACE_FIRST                   2000    // Face menu items start here
#define ID_FACE_LAST                    2100    // Max 100 faces

// Tray menu commands
#define ID_TRAY_SHOW                    3001
#define ID_TRAY_SETTINGS                3002
#define ID_TRAY_EXIT                    3003

// Dialogs
#define IDD_SETTINGS                    400
#define IDD_LOCATION                    401

// Settings dialog controls
#define IDC_CHECK_ONTOP                 4001
#define IDC_CHECK_STARTUP               4002
#define IDC_CHECK_REMEMBER_POS          4003
#define IDC_SLIDER_OPACITY              4004
#define IDC_STATIC_OPACITY              4005

// Location dialog controls
#define IDC_RADIO_ZIPCODE               4101
#define IDC_RADIO_COORDS                4102
#define IDC_EDIT_ZIPCODE                4103
#define IDC_COMBO_COUNTRY               4104
#define IDC_EDIT_LATITUDE               4105
#define IDC_EDIT_LONGITUDE              4106
#define IDC_STATIC_LOCATION_INFO        4107
#define IDC_BTN_LOOKUP                  4108
#define IDC_RADIO_CELSIUS               4109
#define IDC_RADIO_FAHRENHEIT            4110

// Timer IDs
#define IDT_CLOCK                       1

// Tray callback message
#define WM_TRAYICON                     (WM_USER + 100)

// Next default values for new objects
#ifdef APSTUDIO_INVOKED
#ifndef APSTUDIO_READONLY_SYMBOLS
#define _APS_NEXT_RESOURCE_VALUE        102
#define _APS_NEXT_COMMAND_VALUE         40001
#define _APS_NEXT_CONTROL_VALUE         1001
#define _APS_NEXT_SYMED_VALUE           101
#endif
#endif
