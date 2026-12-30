# Platform sources

| Project | Base revision | F21 changes |
| --- | --- | --- |
| LineageOS frameworks/base | abe81da4adf8515555ddc06716df3518fe88a22d | End key policy, tests, tap wake migration, Power HAL reconnect and paginated Quick Settings focus. Handle volume shortcuts, exclude in-call DTMF and link portrait notification footer controls. In Settings and on the lock screen, show wired charging at 100% until the charger reports full. |
| LineageOS Launcher3 | cdbaf5ab58de2cd776730e69ce782831026eaf3d | Compact Home, keypad navigation and TT9 setup on a fresh 4×4 layout. Back returns keypad focus to the widget or dock icon that opened the view. The empty Recents message follows Overview visibility. |
| LineageOS packages/apps/Aperture | 4114d9387aae5509534bee29776edbc934c64c24 | Use automatic video timing when fixed rates are unavailable. Ignore canceled photo key releases and forward default key-up events. Show exposure adjustment only for a variable compensation range. |
| LineageOS packages/apps/Messaging | fdd09215cc9fde3d3d380c92797a9ab6895cc29f | Preserve SMS errors and MMS download status. Label expired MMS in conversations. Restore D-pad Center in the compose field. Hold D-pad Center on the microphone to record a voice attachment. |
| LineageOS packages/apps/Contacts | 117939bb307da6953448ee26d08f65a2526862c9 | Reveal a clipped first action as portrait QuickContact opens. Make room for focused cards on Down release. Allow up to three lines for account names in the Contacts picker. |
| LineageOS packages/apps/DeskClock | 1ecb2d712df706066438973c82c2312695c5cb00 | D-pad Snooze and Dismiss confirmation, focus and shortcut key handling, exact snooze times across clock changes, and dismissal of the next occurrence of a repeating alarm. Preserve that skip when clearing a missed alarm and restore a missing successor. Require matching, uncanceled shortcut releases to dismiss expired timers. |
| LineageOS packages/apps/Dialer | f09a1cd566779c1aaee83a9e45ebae0b64addf87 | In-call dialpad focus, tone ownership, DTMF window metadata, main dialpad focus, hardware digit entry, incoming voice reply navigation and scrolling, and one rejection per text reply. Fit oversized dialpad letters. |
| LineageOS packages/apps/SetupWizard | 9671c5aff0a14ff93e7b0200084e0fe72c444ff8 | Fit the portrait welcome screen to 480 × 640. Offer optional TT9 setup at completion, adapted from [Michal Brzozowski, DumberOS](https://github.com/DumberOS/android_packages_apps_SetupWizard/commit/dcc222682be66bd3403e1b984ed3e054b961e2e2). Keep Welcome open after returning from Accessibility or the emergency dialer. |
| LineageOS packages/apps/Updater | 1623c335bdc527d13f44b1a3cfff3a366e45f904 | Select a smaller matching incremental or the full OTA, download the complete ZIP on F21, hide the streaming switch and stage the care map before applying local A/B updates. Check local update metadata and the signed F21 edition marker before installation. Remove unstarted offers when the F21 channel returns an empty list. |
| LineageOS build/make | 90d006387398ae6899145e6531a304500cfa0f70 | Validate the F21 OTA partition list and include the matching edition in the signed ZIP. Copyright 2008 The Android Open Source Project. |
| LineageOS vendor/lineage | be774b63454706df377dffaeaa2f55a06a4ecb72 | Set ro.ota.allow_downgrade to false for F21 A/B builds. Copyright 2011-15 The CyanogenMod Project, 2017 The LineageOS Project. |
| LineageOS packages/modules/Wifi | a037b186db71f3a2de964875925f026842c24d6f | Notify the previous interface owner when switching between hotspot and client mode without a vendor HAL. |
| LineageOS packages/services/Telephony | ba9e999ccc7b9d710ec8e887d201688e99521684 | Allow ordinary audio calls over registered Wi-Fi voice when cellular service is unavailable. |
| AOSP packages/apps/CarrierConfig | c9f82c3de8293731d4230758dc258916c12335a6 | Verizon fallback VoLTE default |
| AOSP external/drm_hwcomposer | 87daba89b05fabc7f1e9316e3f283f19fd0c45cd | First frame and buffer handling |
| LineageOS external/wpa_supplicant_8 | 4d70ee052a9f65038a24ec7ea2f2bb3f92b17277 | Optional HT fallback for 2.4 GHz hotspots |

Keep the [Android notices](NOTICE) and [hostapd license](COPYING.hostapd).
The [Contacts notices](Contacts.NOTICE) accompany the Android Contacts app.
The hostapd build file uses an extra .in suffix to avoid duplicate Soong modules.

Credit goes to **Michal Brzozowski (miki151), DumberOS Trebuchet**, for
the following work adapted to the Android 17 launcher.

| Original work | F21 adaptation |
| --- | --- |
| [Compact default](https://github.com/DumberOS/android_packages_apps_Trebuchet/commit/4f6c32b96c8183895817e1929923462322a01302) and [clock layout](https://github.com/DumberOS/android_packages_apps_Trebuchet/commit/38a9ac96fcf4e27ffdec53a13fcc2d065151ea55) | Use a 4 × 4 F21 profile with four dock slots. Respect later grid choices. Prefer TT9 and fall back to system keyboard settings. Hide labels and the feed by default while retaining user choices. |
| [Home dialing](https://github.com/DumberOS/android_packages_apps_Trebuchet/commit/98bf692cc77104eb87b4ad1802288817a67de217) and [drawer navigation](https://github.com/DumberOS/android_packages_apps_Trebuchet/commit/106e8d968642cd89320f0a7b9f9344cc95d6fe3b) | Open the dialer on a matching short release of a digit, star or hash. Ignore canceled and repeated presses. Move between the dock and drawer with Down and Up. |
| [Widget activation](https://github.com/DumberOS/android_packages_apps_Trebuchet/commit/b6d5c59adba93e65b2875e684ee5b826fb762571) and [discovery bounce](https://github.com/DumberOS/android_packages_apps_Trebuchet/commit/bf153f0fd0b370ea610ba6ea717f794028bb6f3f) | Accept Center and numpad Enter on widgets. Skip the drawer hint on the compact grid. |
| [Recents focus](https://github.com/DumberOS/android_packages_apps_Trebuchet/commit/d94feccd53fe90842b03d321eb291864a61f1a61) and [Up to dismiss](https://github.com/DumberOS/android_packages_apps_Trebuchet/commit/2937e3972857864d024e0dbf3922a2041f158d9e) | Focus the visible task in keypad mode. Dismiss only a focused card on the initial Up press. |
