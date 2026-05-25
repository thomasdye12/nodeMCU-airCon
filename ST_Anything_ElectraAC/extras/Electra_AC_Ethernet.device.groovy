/**
 *  Electra AC Ethernet
 *
 *  Simple SmartThings/Hubitat-style Groovy device handler for the
 *  ST_Anything_ElectraAC_ESP8266WiFi sketch.
 */

metadata {
    definition (name: "Electra AC Ethernet", namespace: "local", author: "Thomas/Codex") {
        capability "Actuator"
        capability "Sensor"
        capability "Switch"
        capability "Refresh"

        attribute "acMode", "string"
        attribute "coolingSetpoint", "number"
        attribute "heatingSetpoint", "number"
        attribute "fanSpeed", "string"
        attribute "acConfig", "string"
        attribute "acStatus", "string"

        command "setAc", ["string", "number", "string"]
        command "setMode", ["string"]
        command "setTemperature", ["number"]
        command "setFanSpeed", ["string"]
    }

    preferences {
        input "ip", "text", title: "Arduino IP Address", required: true, displayDuringSetup: true
        input "port", "text", title: "Arduino Port", required: true, displayDuringSetup: true
        input "mac", "text", title: "Arduino MAC Addr / DNI", required: true, displayDuringSetup: true
        input "deviceName", "text", title: "ST_Anything executor name", defaultValue: "ac1", required: true
    }

    tiles {
        standardTile("switch", "device.switch", width: 2, height: 2, canChangeIcon: true, canChangeBackground: true) {
            state "on", label: '${name}', action: "switch.off", icon: "st.thermostat.heating-cooling", backgroundColor: "#79b821"
            state "off", label: '${name}', action: "switch.on", icon: "st.thermostat.heating-cooling", backgroundColor: "#ffffff"
        }
        valueTile("config", "device.acConfig", width: 4, height: 1) {
            state "default", label: '${currentValue}'
        }
        standardTile("refresh", "device.refresh", inactiveLabel: false, decoration: "flat") {
            state "default", label: '', action: "refresh.refresh", icon: "st.secondary.refresh"
        }

        main(["switch"])
        details(["switch", "config", "refresh"])
    }
}

def parse(String description) {
    def msg = parseLanMessage(description)
    def bodyString = msg.body?.trim()
    if (!bodyString) return

    log.debug "AC parse: ${bodyString}"
    def parts = bodyString.split(" ", 2)
    if (parts.size() < 2) return

    def name = parts[0]
    def value = parts[1]
    def configuredName = settings.deviceName ?: "ac1"

    if (name == configuredName) {
        if (value in ["on", "off"]) {
            return createEvent(name: "switch", value: value)
        }
        return createEvent(name: "acStatus", value: value, displayed: false)
    }

    if (name == "${configuredName}Config") {
        return createEvent(name: "acConfig", value: value)
    }

    if (name == "${configuredName}Mode") {
        return createEvent(name: "acMode", value: value)
    }

    if (name == "${configuredName}Temp") {
        def setpoint = value as Integer
        sendEvent(name: "coolingSetpoint", value: setpoint)
        sendEvent(name: "heatingSetpoint", value: setpoint)
        return
    }

    if (name == "${configuredName}Fan") {
        return createEvent(name: "fanSpeed", value: value)
    }
}

private getHostAddress() {
    return "${settings.ip}:${settings.port}"
}

private getDeviceName() {
    return settings.deviceName ?: "ac1"
}

private sendEthernet(String message) {
    log.debug "Sending AC command: ${message}"
    def encoded = message.replace(" ", "%20")
    return new physicalgraph.device.HubAction(
        method: "POST",
        path: "/${encoded}?",
        headers: [ HOST: "${getHostAddress()}" ]
    )
}

def on() {
    sendEthernet("${getDeviceName()} on")
}

def off() {
    sendEthernet("${getDeviceName()} off")
}

def refresh() {
    sendEthernet("${getDeviceName()} refresh")
}

def setAc(String mode, Number temp, String fan) {
    mode = mode?.toLowerCase()
    fan = fan?.toLowerCase()
    sendEthernet("${getDeviceName()} ${mode}_${temp as Integer}_${fan}")
}

def setMode(String mode) {
    sendEthernet("${getDeviceName()} mode ${mode?.toLowerCase()}")
}

def setTemperature(Number temp) {
    sendEthernet("${getDeviceName()} temp ${temp as Integer}")
}

def setFanSpeed(String fan) {
    sendEthernet("${getDeviceName()} fan ${fan?.toLowerCase()}")
}

def configure() {
    if (device.deviceNetworkId != settings.mac) {
        device.deviceNetworkId = settings.mac
    }
}
