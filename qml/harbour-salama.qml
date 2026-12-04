// EXPERIMENT #74: bare Sailfish.WebView window, no Salama QML. Not for merge.
import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.WebView 1.0

ApplicationWindow {
    allowedOrientations: Orientation.Portrait
    initialPage: Component {
        Page {
            WebView {
                anchors.fill: parent
                url: "http://127.0.0.1:8765/"
            }
        }
    }
    cover: Component {
        CoverBackground {
            Label { anchors.centerIn: parent; text: "mem74" }
        }
    }
}
