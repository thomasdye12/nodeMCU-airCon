<?php

$GLOBALS["DeviceConfigured"] = true;

class HubDuinoElectraACEthernet
{
    public $device;

    public function __construct($device)
    {
        $this->device = $device;
    }

    public function refresh()
    {
        return $this->sendNodeMCUCommand($this->getAcDeviceName() . " refresh");
    }

    public function on()
    {
        return $this->sendNodeMCUCommand($this->getAcDeviceName() . " on");
    }

    public function off()
    {
        return $this->sendNodeMCUCommand($this->getAcDeviceName() . " off");
    }

    public function cool()
    {
        return $this->setMode("cool");
    }

    public function heat()
    {
        return $this->setMode("heat");
    }

    public function setAc($mode, $temperature, $fan)
    {
        $mode = strtolower(trim((string)$mode));
        $fan = $this->normaliseFan($fan);
        $temperature = (int)$temperature;

        if (!$this->isValidMode($mode) || !$this->isValidFan($fan) || !$this->isValidTemperature($temperature)) {
            return DevicesAPI_CurrentState($this->device["id"]);
        }

        return $this->sendNodeMCUCommand($this->getAcDeviceName() . " " . $mode . "_" . $temperature . "_" . $fan);
    }

    public function setMode($mode)
    {
        $mode = strtolower(trim((string)$mode));
        if (!$this->isValidMode($mode)) {
            return DevicesAPI_CurrentState($this->device["id"]);
        }

        return $this->sendNodeMCUCommand($this->getAcDeviceName() . " mode " . $mode);
    }

    public function setTemperature($temperature)
    {
        $temperature = (int)$temperature;
        if (!$this->isValidTemperature($temperature)) {
            return DevicesAPI_CurrentState($this->device["id"]);
        }

        return $this->sendNodeMCUCommand($this->getAcDeviceName() . " temp " . $temperature);
    }

    public function setCoolingSetpoint($temperature)
    {
        return $this->setTemperature($temperature);
    }

    public function setHeatingSetpoint($temperature)
    {
        return $this->setTemperature($temperature);
    }

    public function setFanSpeed($fan)
    {
        $fan = $this->normaliseFan($fan);
        if (!$this->isValidFan($fan)) {
            return DevicesAPI_CurrentState($this->device["id"]);
        }

        return $this->sendNodeMCUCommand($this->getAcDeviceName() . " fan " . $fan);
    }

    public function fanLow()
    {
        return $this->setFanSpeed("low");
    }

    public function fanMedium()
    {
        return $this->setFanSpeed("mid");
    }

    public function fanHigh()
    {
        return $this->setFanSpeed("high");
    }

    public function sendres($update)
    {
        $update = rawurldecode($update);

        $this->sendLocalEvent("InboundCommand", $update, "command from " . ($this->device["System"]["IP"] ?? "unknown") . ": " . $update);

        $parts = explode(" ", trim($update), 2);
        if (count($parts) < 2) {
            return DevicesAPI_CurrentState($this->device["id"]);
        }

        $name = $parts[0];
        $value = trim($parts[1]);
        $acName = $this->getAcDeviceName();

        if (!isset($this->device["System"]["IP"])) {
            $IP = $this->GetIPforNodeMCU();
            if ($IP !== null) {
                global $Devices;
                $Devices->updateOne(["id" => $this->device["id"]], ['$set' => ["System.IP" => $IP]], ["upsert" => true]);
            }
        }

        switch ($name) {
            case $acName:
                if ($value === "on" || $value === "off") {
                    $this->sendLocalEvent("switch", $value, "AC is " . $value);
                } else {
                    $this->sendLocalEvent("acStatus", $value, "AC status " . $value);
                }
                break;

            case $acName . "Config":
                $this->sendLocalEvent("acConfig", $value, "AC config " . $value);
                $this->updateFromConfig($value);
                break;

            case $acName . "Mode":
                $this->sendLocalEvent("acMode", $value, "AC mode " . $value);
                break;

            case $acName . "Temp":
                $temperature = (int)$value;
                $this->sendLocalEvent("temperature", $temperature, "AC temperature " . $temperature);
                $this->sendLocalEvent("coolingSetpoint", $temperature, "AC cooling setpoint " . $temperature);
                $this->sendLocalEvent("heatingSetpoint", $temperature, "AC heating setpoint " . $temperature);
                break;

            case $acName . "Fan":
                $this->sendLocalEvent("fanSpeed", $value, "AC fan " . $value);
                break;

            default:
                $this->sendLocalEvent("unhandledInboundCommand", $update, "Unhandled AC command " . $update);
                break;
        }

        return DevicesAPI_CurrentState($this->device["id"]);
    }

    public function fallBack($update)
    {
        $hubitatUrl = $this->getHubitatApiBaseUrl();
        if ($hubitatUrl === null || !isset($GLOBALS["HubitatApiKey"])) {
            $this->sendLocalEvent("fallbackError", $update, "Hubitat API URL or token is not configured");
            return;
        }

        $url = $hubitatUrl . "/devices/" . $this->device["id"] . "/sendres/" . rawurlencode($update) . "?access_token=" . rawurlencode($GLOBALS["HubitatApiKey"]);
        file_get_contents($url);
        echo "fallBack";
    }

    public function GetIPforNodeMCU()
    {
        if (isset($this->device["System"]["IP"])) {
            return $this->device["System"]["IP"];
        }

        $hubitatUrl = $this->getHubitatApiBaseUrl();
        if ($hubitatUrl === null || !isset($GLOBALS["HubitatApiKey"])) {
            return null;
        }

        $url = $hubitatUrl . "/devices/" . $this->device["id"] . "?access_token=" . rawurlencode($GLOBALS["HubitatApiKey"]);
        $data = file_get_contents($url);
        $data = json_decode($data, true);
        $data = $data["attributes"] ?? [];

        foreach ($data as $value) {
            if ($value["name"] == "IP") {
                return $value["currentValue"] ?? null;
            }
        }

        return null;
    }

    public function Update_firmware()
    {
        $IP = $this->GetIPforNodeMCU();
        if ($IP == null) {
            return;
        }

        $deployUrl = $this->getFirmwareDeployUrl();
        $deployPass = $this->getFirmwareDeployPass();

        if ($deployUrl === null || $deployPass === null) {
            $this->sendLocalEvent("firmwareUpdateError", $IP, "Firmware deployment URL or password is not configured");
            return;
        }

        $postinfo = [
            "ip" => $IP,
            "pass" => $deployPass,
            "platform" => "esp8266",
            "board" => "nodemcuv2"
        ];

        $curl = curl_init();
        curl_setopt_array($curl, [
            CURLOPT_URL => $deployUrl,
            CURLOPT_RETURNTRANSFER => true,
            CURLOPT_ENCODING => "",
            CURLOPT_MAXREDIRS => 10,
            CURLOPT_TIMEOUT => 0,
            CURLOPT_FOLLOWLOCATION => true,
            CURLOPT_HTTP_VERSION => CURL_HTTP_VERSION_1_1,
            CURLOPT_CUSTOMREQUEST => "POST",
            CURLOPT_POSTFIELDS => json_encode($postinfo),
            CURLOPT_HTTPHEADER => [
                "Content-Type: application/json"
            ],
        ]);

        $response = curl_exec($curl);
        curl_close($curl);

        $response = json_decode($response, true);
        Grafana_Loki_Log("NodeMCU_Update", $IP, $response);
        return $response;
    }

    private function sendNodeMCUCommand($command)
    {
        $IP = $this->device["System"]["IP"] ?? null;
        if ($IP == null) {
            $IP = $this->GetIPforNodeMCU();
        }

        if ($IP == null) {
            $this->sendLocalEvent("outboundCommandError", $command, "No NodeMCU IP set");
            return DevicesAPI_CurrentState($this->device["id"]);
        }

        if (!filter_var($IP, FILTER_VALIDATE_IP)) {
            $this->sendLocalEvent("outboundCommandError", $command, "Invalid NodeMCU IP " . $IP);
            return DevicesAPI_CurrentState($this->device["id"]);
        }

        $encodedCommand = rawurlencode($command);
        $url = "http://127.0.0.1:39501/api/v1/nodemcu/" . $IP . "/" . $encodedCommand;
        file_get_contents($url);

        $this->sendLocalEvent("outboundCommand", $command, "Sent command to " . $IP . ": " . $command);
        return DevicesAPI_CurrentState($this->device["id"]);
    }

    private function updateFromConfig($config)
    {
        $parts = explode("_", $config);
        if (count($parts) !== 3) {
            return;
        }

        $mode = $parts[0];
        $temperature = (int)$parts[1];
        $fan = $parts[2];

        if ($this->isValidMode($mode)) {
            $this->sendLocalEvent("acMode", $mode, "AC mode " . $mode);
        }

        if ($this->isValidTemperature($temperature)) {
            $this->sendLocalEvent("temperature", $temperature, "AC temperature " . $temperature);
            $this->sendLocalEvent("coolingSetpoint", $temperature, "AC cooling setpoint " . $temperature);
            $this->sendLocalEvent("heatingSetpoint", $temperature, "AC heating setpoint " . $temperature);
        }

        if ($this->isValidFan($fan)) {
            $this->sendLocalEvent("fanSpeed", $fan, "AC fan " . $fan);
        }
    }

    private function sendLocalEvent($name, $value, $descriptionText = "")
    {
        $event = [
            "name" => $name,
            "value" => $value,
            "descriptionText" => $descriptionText,
            "type" => "physical",
            "isStateChange" => true
        ];

        sendEvent($this->device, $event);
    }

    private function getAcDeviceName()
    {
        return $this->device["System"]["stAnythingName"] ?? "ac1";
    }

    private function getHubitatApiBaseUrl()
    {
        $url = $this->device["System"]["hubitatApiBaseUrl"] ?? ($GLOBALS["HubitatApiBaseUrl"] ?? null);
        if ($url === null) {
            return null;
        }

        return rtrim($url, "/");
    }

    private function getFirmwareDeployUrl()
    {
        return $this->device["System"]["firmwareDeployUrl"] ?? ($GLOBALS["FirmwareDeployUrl"] ?? null);
    }

    private function getFirmwareDeployPass()
    {
        return $this->device["System"]["firmwareDeployPass"] ?? ($GLOBALS["FirmwareDeployPass"] ?? null);
    }

    private function normaliseFan($fan)
    {
        $fan = strtolower(trim((string)$fan));
        if ($fan === "medium") {
            return "mid";
        }
        return $fan;
    }

    private function isValidMode($mode)
    {
        return in_array($mode, ["cool", "heat"], true);
    }

    private function isValidFan($fan)
    {
        return in_array($fan, ["low", "mid", "high"], true);
    }

    private function isValidTemperature($temperature)
    {
        return $temperature >= 16 && $temperature <= 32;
    }
}
