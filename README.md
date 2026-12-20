# Wi-Fi QR codes in Settings — Patchmanager patch for Sailfish OS

Add a Wi-Fi network by scanning its QR code, and share a saved network with a QR code, directly in **Settings → WLAN**.

**This is not a new application.** Everything happens in the stock Settings pages of Sailfish OS: the WLAN page, the stock "Add network" page and the page of a saved network. Nothing new appears in the app grid and no service is added. It is a Patchmanager patch plus a small QML module (package `qml-bigbob-fun-wlanqr`), which reads and draws the QR codes with **zxing-cpp**, a library that Jolla already ships on the phone.

Tested only on the **Jolla Phone (2026)** with **Sailfish OS 5.2.0.23**.

![The six screens in order: WLAN menu, camera scanner, gallery, Add network filled, saved network menu, sharing page](screenshots/overview.png)

From left to right, in the order you meet them: 1. Settings → WLAN with its pull-down menu open, the two added entries between the stock ones; 2. the camera scanner with the torch on (**Add a network from a QR code**); 3. or the gallery, opened directly by **Add a network from an image**; 4. the stock "Add network" page, filled from the code; 5. the page of the saved network with its pull-down menu open, **Share with a QR code** above the stock **Edit**; 6. the sharing page. The network "Demo-WiFi", its password, the other network names and the hardware address are made up, and my own pictures in the gallery are blurred. A screenshot cannot capture the camera stream, so the test code was added into the viewfinder of screen 2.

## What it adds

| Where | Stock | With this patch |
|---|---|---|
| Settings → WLAN, pull-down menu | Advanced, Connect to internet | + **Add a network from a QR code**, **Add a network from an image** |
| "Add network" page, pull-down menu | none | **Scan a QR code**, **Read a QR code from an image** |
| Page of a saved network, pull-down menu | Edit | + **Share with a QR code** |

## Adding a network

1. Settings → WLAN, pull down:
   - **Add a network from a QR code**: point the camera at the code (router sticker, another phone, poster). A torch button is in the corner of the viewfinder.
   - **Add a network from an image**: the gallery opens directly, without the camera; pick the image or screenshot of the code. Going back without picking returns to the WLAN page.
2. The stock "Add network" page opens, filled: name, security, password, hidden network.
3. Check it and tap **Save**, as for a network typed by hand.

Nothing is saved before you tap **Save**. A QR code that is not a Wi-Fi network (a web link…) is shown as text and ignored.

<img src="screenshots/image-messages.png" alt="Messages when the image holds no QR code, or a QR code that is not a Wi-Fi network" width="600">

The standard `WIFI:` format is supported, the one written by Android, many routers and QR code generators:

| Field | Values |
|---|---|
| `T:` security | `WPA`, `WPA2` → WPA/WPA2 PSK · `WPA3`, `SAE` → WPA3 · `WEP` · `nopass` or empty → open |
| `S:` / `P:` | network name / password, with the `\;` `\,` `\:` `\\` `\"` escapes |
| `H:true` | hidden network |
| `E:`, `PH2:`, `I:`, `A:` | 802.1X: method (PEAP, TTLS, TLS), inner authentication, identity, anonymous identity |

## Sharing a network

Open a saved network in Settings → WLAN, pull down, **Share with a QR code**. The page shows a large code on a white background, drawn with round dots and a Wi-Fi logo in the middle (error correction level H, so the logo does not prevent reading), with the network name written under it. Below come the network name and the password, hidden until you tap it. A phone camera that understands Wi-Fi QR codes can join with it.

Shared: open, WEP, WPA/WPA2 and WPA3 networks. Not shared: 802.1X (enterprise) networks, whose credentials are personal.

The password is read the same way as the stock "Edit" page reads it, which already shows it: Settings has the right to read it from connman, other apps do not.

## Test codes

The [`test`](test) folder holds a code of the made-up network `Demo-WiFi` (password `demo-password-123`), in the same style as the sharing page, made with [`tools/styled-wifi-qr.sh`](tools/styled-wifi-qr.sh). It uses error correction level H and decodes with zxing-cpp (the module) and with zbar.

<img src="test/demo-wifi-qr-styled.png" alt="Test QR code of the made-up network Demo-WiFi" width="300">

Discussion and feedback: [forum.sailfishos.org/t/38070](https://forum.sailfishos.org/t/38070).

## Install

1. Install [Patchmanager](https://openrepos.net/content/patchmanager/patchmanager) 3.x.
2. Install the module, as root: `rpm -Uvh qml-bigbob-fun-wlanqr-1.0.5-1.bigbob.fun.aarch64.rpm` (from the [release](../../releases), or built from [`module`](module) with `sfdk build`).
3. As root, copy the `patch` folder to `/usr/share/patchmanager/patches/bigbob.fun-wlan-qr/` (it must contain `patch.json` and `unified_diff.patch`).
4. In Settings → Patchmanager, apply **WLAN: add or share a network with a QR code (bigbob.fun)**, then restart Settings, which stays loaded in the background: as root, `pkill -x jolla-settings` (it starts again by itself).

To remove it, unapply the patch in Patchmanager, restart Settings the same way, then `rpm -e qml-bigbob-fun-wlanqr`.

## How it works

- **Patch** (three QML files of `/usr/share/jolla-settings/pages/wlan/`, no binary): `mainpage.qml` (menu entry), `AddNetworkDialog.qml` (scanner menus; the result is written into the page's own `NetworkConfig`), `NetworkDetailsPage.qml` (share menu). The network is created by the stock code (`createServiceSync`), connman is not changed.
- **Module** `bigbob.fun.wlanqr` (C++ and QML, BSD-3-Clause): `QrScanner` grabs the viewfinder every 300 ms and decodes it with zxing-cpp in a worker thread, or decodes an image file; `parseWifi()` reads the `WIFI:` format; `QrCodeItem` draws a code, styled (round dots, ring finder patterns, Wi-Fi logo) or classic; `WifiQrScanPage` and `WifiQrSharePage` are the two new pages.

## Limits

- Tested only on the Jolla Phone (2026), Sailfish OS 5.2.0.23. The patch declares only that version as compatible.
- The camera is opened in video mode, the only mode where this phone accepts the torch. In that mode its viewfinder arrives turned by 90°, which the page compensates with a fixed rotation: **on another device the preview may be turned**. Reading still works, since the decoder tries all rotations.
- The added texts are in French when the phone language is French, in English otherwise.

## Licence

My changes are released under the BSD 3-Clause licence, see [LICENSE](LICENSE). The context lines inside `unified_diff.patch` come from Jolla's files and remain under their original licences (proprietary, © Jolla Ltd. and Open Mobile Platform LLC). zxing-cpp is under the Apache 2.0 licence and is not included here.

---

*(Written with help from Claude Code; tested and checked by me.)*
