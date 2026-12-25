// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0
import harbour.salama 1.0
import "../components"

Page {
    id: detailsPage

    property string url
    property string title
    property Item view
    property SitePermissionNames siteNames: SitePermissionNames {}

    readonly property string origin: SitePermissions.originOf(url)
    property ConnectionCheck check: ConnectionCheck {
        view: detailsPage.view
        url: detailsPage.url
    }
    readonly property bool https: check.https
    readonly property var security: check.security
    readonly property bool tlsBroken: check.broken
    readonly property bool secure: https && !tlsBroken
    readonly property bool certificateUnread:
        !!security && security.notValidAtThisTime === true && security.domainMismatch === true
        && security.untrusted === true
    readonly property string reason: {
        if (!tlsBroken || certificateUnread) {
            return ""
        }
        if (security.notValidAtThisTime) {
            return qsTr("The certificate has expired or is not yet valid")
        }
        if (security.domainMismatch) {
            return qsTr("The certificate is for another site")
        }
        return security.untrusted ? qsTr("The certificate is not trusted") : ""
    }
    readonly property bool trackingOff:
        PrivacySettings.trackingProtection === PrivacySettings.TrackingProtectionOff
        || (SitePermissions.revision,
            SitePermissions.decision(SitePermissions.TrackingProtection, origin)
            === SitePermissions.Allow)
    readonly property bool cookiesShown:
        trackingOff || (SitePermissions.revision,
                        SitePermissions.decision(SitePermissions.Cookies, origin)
                        !== SitePermissions.Default)
    readonly property int exceptions: (SitePermissions.revision, SitePermissions.originCount(origin))

    objectName: "siteDetailsPage"
    allowedOrientations: Orientation.Portrait

    Component.onCompleted: SitePermissions.refresh()

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height

        PullDownMenu {
            objectName: "siteDetailsPulley"
            visible: detailsPage.exceptions > 0

            MenuItem {
                objectName: "clearSitePermissionsMenuItem"
                text: qsTr("Clear site permissions")
                onClicked: {
                    var wasOff = SitePermissions.decision(SitePermissions.TrackingProtection,
                                                          detailsPage.origin) === SitePermissions.Allow
                    SitePermissions.removeAllForOrigin(detailsPage.origin)
                    if (wasOff && detailsPage.view && detailsPage.view.reload) {
                        detailsPage.view.reload()
                    }
                }
            }
        }

        Column {
            id: column

            width: parent.width

            PageHeader {
                title: SearchSettings.displayAddress(detailsPage.url)
                description: detailsPage.title
            }

            SiteSecurityHero {
                visible: !detailsPage.https || !detailsPage.check.inReader
                secure: detailsPage.secure
                verifiedBy: connection.issuerName
                reason: detailsPage.reason
            }

            SiteConnectionDetails {
                id: connection

                security: detailsPage.https ? detailsPage.security : null
            }

            SectionHeader {
                objectName: "siteTrackingSection"
                visible: detailsPage.origin.length > 0
                text: detailsPage.siteNames.kindName(SitePermissions.TrackingProtection)
            }

            SiteTrackingSwitch {
                visible: detailsPage.origin.length > 0
                origin: detailsPage.origin
                view: detailsPage.view
                blockedTrackers: !!detailsPage.security && !!detailsPage.security.blockedTrackingContent
            }

            SectionHeader {
                objectName: "sitePermissionsSection"
                visible: detailsPage.origin.length > 0
                //: Heading over what the site may do
                text: qsTr("Permissions")
            }

            Repeater {
                model: detailsPage.origin.length > 0
                       ? [SitePermissions.Notifications, SitePermissions.Popups,
                          SitePermissions.Cookies, SitePermissions.Location,
                          SitePermissions.Camera, SitePermissions.Microphone]
                       : []

                SiteDecisionRow {
                    objectName: "siteDecisionRow"
                    width: column.width
                    visible: modelData !== SitePermissions.Cookies || detailsPage.cookiesShown
                    kind: modelData
                    origin: detailsPage.origin
                }
            }

            Item {
                width: parent.width
                height: Theme.paddingLarge
            }
        }

        VerticalScrollDecorator {}
    }
}
