Name:       qml-bigbob-fun-wlanqr
Version:    1.0.5
Release:    1.bigbob.fun
Summary:    QML: Wi-Fi QR code scanner (camera or image) for Settings > WLAN
License:    BSD-3-Clause
URL:        https://github.com/bigbob-fun
Source0:    %{name}-%{version}.tar.gz
BuildRequires: pkgconfig(Qt5Qml)
BuildRequires: pkgconfig(Qt5Quick)
BuildRequires: pkgconfig(Qt5Concurrent)
BuildRequires: zxing-cpp-devel
Requires:   zxing-cpp
Requires:   qt5-qtdeclarative-import-multimedia
Requires:   sailfish-components-pickers-qt5

%description
QML module bigbob.fun.wlanqr: QrScanner (QR decoding with the system zxing-cpp,
from a camera viewfinder or an image file, plus a parser for the standard
"WIFI:T:WPA;S:ssid;P:password;;" payload) and WifiQrScanPage. Used by the
Patchmanager patch bigbob.fun-wlan-qr (add a Wi-Fi network from a QR code).

%prep
%setup -q -n %{name}-%{version}

%build
%qmake5
%make_build

%install
%qmake5_install

%files
%{_libdir}/qt5/qml/bigbob/fun/wlanqr
