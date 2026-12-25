pragma Singleton
import QtQuick 2.6

QtObject {
    property var notifications: []
    property var observers: []
    property bool viewsWait: false
    property var files: []

    signal initialized()
    signal recvObserve(string message, var data)

    function addObserver(topic) {
        var list = observers
        list.push(topic)
        observers = list
    }

    function notifyObservers(topic, value) {
        var list = notifications
        list.push({ "topic": topic, "value": value })
        notifications = list
    }
}
