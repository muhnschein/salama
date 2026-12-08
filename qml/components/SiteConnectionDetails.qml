// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0

Column {
    id: details

    property var security

    readonly property string issuedTo: plain(security ? security.subjectDisplayName : "")
    readonly property string issuerOrganization: {
        var cert = security ? security.serverCertDetails : null
        return plain(cert && cert.Issuer ? cert.Issuer.organizationName : "")
    }
    readonly property string issuerCode: plain(security ? security.issuerDisplayName : "")
    readonly property string issuerName: issuerOrganization || issuerCode
    readonly property string issuedBy: issuerOrganization && issuerCode !== issuerOrganization
                                       ? issuerOrganization + " (" + issuerCode + ")" : issuerName
    readonly property string validUntil: {
        var expiry = security ? security.expiryDate : null
        if (!expiry || isNaN(new Date(expiry).getTime())) {
            return ""
        }
        //: How a certificate's last day is written, as Qt reads a date format: "14 Dec 2026"
        return Qt.formatDate(new Date(expiry), qsTr("d MMM yyyy"))
    }
    readonly property string protocol: {
        var version = security ? security.protocolVersion : -1
        return ["SSL 3.0", "TLS 1.0", "TLS 1.1", "TLS 1.2", "TLS 1.3"][version] || ""
    }
    readonly property string cipher: plain(security ? security.cipherName : "")
    readonly property bool hasDetails: issuedTo.length > 0 || issuedBy.length > 0
                                       || validUntil.length > 0 || protocol.length > 0
                                       || cipher.length > 0

    function plain(value) {
        return value ? String(value) : ""
    }

    objectName: "siteConnectionDetails"
    width: parent.width
    visible: hasDetails

    SectionHeader {
        //: Heading over what is known of a site's connection
        text: qsTr("Connection")
    }

    DetailItem {
        objectName: "siteIssuedTo"
        visible: value.length > 0
        //: Whom a site's certificate was issued to
        label: qsTr("Issued to")
        value: details.issuedTo
    }

    DetailItem {
        objectName: "siteVerifiedBy"
        visible: value.length > 0
        //: Who issued a site's certificate
        label: qsTr("Verified by")
        value: details.issuedBy
    }

    DetailItem {
        objectName: "siteValidUntil"
        visible: value.length > 0
        //: The last day a site's certificate is good
        label: qsTr("Valid until")
        value: details.validUntil
    }

    DetailItem {
        objectName: "siteProtocol"
        visible: value.length > 0
        //: The protocol the connection to a site uses
        label: qsTr("Protocol")
        value: details.protocol
    }

    DetailItem {
        objectName: "siteCipherSuite"
        visible: value.length > 0
        //: The cipher suite the connection to a site uses
        label: qsTr("Cipher suite")
        value: details.cipher
    }
}
