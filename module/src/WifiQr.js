// SPDX-License-Identifier: BSD-3-Clause
.pragma library
.import Connman 0.2 as Connman

function isFrench() {
    return Qt.locale().name.indexOf("fr") === 0
}

function tr(fr, en) {
    return isFrench() ? fr : en
}

// Fills a Sailfish NetworkConfig (Settings > WLAN > Add network) from QrScanner.parseWifi().
function apply(network, info) {
    var S = Connman.NetworkService
    network.ssid = info.ssid
    network.hidden = info.hidden
    switch (info.security) {
    case "none":   network.securityType = S.SecurityNone; break
    case "wep":    network.securityType = S.SecurityWEP; break
    case "sae":    network.securityType = S.SecuritySAE; break
    case "psksae": network.securityType = S.SecurityPSKSAE; break
    case "eap":    network.securityType = S.SecurityIEEE802; break
    default:       network.securityType = S.SecurityPSK; break
    }
    if (info.security === "eap") {
        if (info.eap === "TTLS")
            network.eapMethod = S.EapTTLS
        else if (info.eap === "TLS")
            network.eapMethod = S.EapTLS
        else
            network.eapMethod = S.EapPEAP
        if (info.phase2 !== "")
            network.phase2 = info.phase2
        network.identity = info.identity
        network.anonymousIdentity = info.anonymousIdentity
    }
    network.passphrase = info.security === "none" ? "" : info.password
}

function escapeField(value) {
    return String(value).replace(/([\\;,:"])/g, "\\$1")
}

// Builds the standard "WIFI:" payload for a connman NetworkService (null if not shareable).
function payload(network) {
    var S = Connman.NetworkService
    var type
    switch (network.securityType) {
    case S.SecurityNone:   type = "nopass"; break
    case S.SecurityWEP:    type = "WEP"; break
    case S.SecurityPSK:    type = "WPA"; break
    case S.SecurityPSKSAE: type = "WPA"; break   // WPA2/WPA3 transition: WPA2 clients still join
    case S.SecuritySAE:    type = "SAE"; break
    default:               return null           // 802.1X (EAP): personal credentials, not shared
    }
    var out = "WIFI:T:" + type + ";S:" + escapeField(network.name) + ";"
    if (type !== "nopass") {
        if (!network.passphraseAvailable || !network.passphrase)
            return null
        out += "P:" + escapeField(network.passphrase) + ";"
    }
    if (network.hidden)
        out += "H:true;"
    return out + ";"
}

function canShare(network) {
    var S = Connman.NetworkService
    return !!network && (network.securityType === S.SecurityNone
                         || network.securityType === S.SecurityWEP
                         || network.securityType === S.SecurityPSK
                         || network.securityType === S.SecurityPSKSAE
                         || network.securityType === S.SecuritySAE)
}
