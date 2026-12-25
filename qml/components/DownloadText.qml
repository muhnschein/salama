// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0
import harbour.salama 1.0

QtObject {
    function progress(size, percent) {
        if (size > 0) {
            //: A download's progress: "3.1 MB of 7.4 MB · 42%"
            return qsTr("%1 of %2 · %3%").arg(DownloadModel.formatSize(size * percent / 100))
                                        .arg(DownloadModel.formatSize(size)).arg(percent)
        }
        //: A download whose size the site didn't tell, so that there is no percentage to show
        return percent > 0 ? qsTr("Downloading, %1%").arg(percent) : qsTr("Downloading")
    }

    function status(download) {
        return state(download) || arrived(download, download.site)
    }

    function markedStatus(download, markedSite) {
        var said = state(download)
        return said ? escaped(said) : arrived(download, markedSite)
    }

    function escaped(text) {
        return text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
    }

    function arrived(download, site) {
        if (download.size === 0) {
            return site
        }
        var size = DownloadModel.formatSize(download.size)
        return site.length > 0 ? size + " · " + site : size
    }

    function state(download) {
        if (download.status === DownloadModel.Running) {
            return progress(download.size, download.progress)
        }
        if (download.status === DownloadModel.Failed) {
            return qsTr("Failed")
        }
        if (download.status === DownloadModel.Canceled) {
            if (!download.resumable) {
                //: A download stopped in an earlier run, which can only start over
                return qsTr("Stopped")
            }
            if (!download.progressKnown) {
                //: A download stopped part way, which can go on. Its size isn't known, so there is no percentage
                return qsTr("Paused")
            }
            //: A download stopped part way, which can go on: "Paused · 42%"
            return qsTr("Paused · %1%").arg(download.progress)
        }
        if (!download.fileExists) {
            //: A download whose file has been deleted or moved since
            return qsTr("File not found")
        }
        return ""
    }

    function fileIcon(mimeType, name) {
        var type = String(mimeType).toLowerCase()
        var ending = String(name).toLowerCase().replace(/^.*\./, "")
        if (type.indexOf("image/") === 0) {
            return "image://theme/icon-m-file-image"
        }
        if (type.indexOf("audio/") === 0) {
            return "image://theme/icon-m-file-audio"
        }
        if (type.indexOf("video/") === 0) {
            return "image://theme/icon-m-file-video"
        }
        if (type === "application/pdf" || ending === "pdf") {
            return "image://theme/icon-m-file-pdf"
        }
        if (type === "application/x-rpm" || ending === "rpm") {
            return "image://theme/icon-m-file-rpm"
        }
        if (/zip|tar|gzip|bzip|xz|7z|rar|compressed/.test(type)
                || ["zip", "tar", "gz", "bz2", "xz", "7z", "rar"].indexOf(ending) >= 0) {
            return "image://theme/icon-m-file-archive-folder"
        }
        if (type.indexOf("text/") === 0 || /document|msword|opendocument/.test(type)) {
            return "image://theme/icon-m-file-document"
        }
        return "image://theme/icon-m-file-other"
    }
}
