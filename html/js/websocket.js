// JavaScript source code
///<reference path="http://ajax.aspnetcdn.com/ajax/jQuery/jquery-1.7.2-vsdoc.js" />

var wsUri = "ws://" + window.location.host + "/websocket/ws.cgi";
//var inputGraph1;
//var inputGraph2;
var txPacket;
var peakCurrent;
var pulseWidth;
var pulseCount;
var continuousClockRate;
var powerButton;
var modePulsed;
var modePulseTrain;
var modeClocked;
var modeManual;
var modeExternal;

var powerOn;
var packetNumber;
var peakCurrentValue;
var pulseWidthValue;
var pulseCountValue;
var continuousClockRateValue;

function setModeManual() {
    txPacket.MODE = "MANUAL";
}
function setModePulseTrain() {
    txPacket.MODE = "PULSE_TRAIN";
}
function setModeExternal() {
    txPacket.MODE = "EXTERNAL";
}
function setModeClocked() {
    txPacket.MODE = "CLOCKED";
}
function setModePulsed() {
    txPacket.MODE = "PULSED";
}

function powerToggle() {
    if (powerOn == false) {
        powerOn = true;
        powerButton.value = "ON";
        txPacket.POWER = "ON";
    } else {
        powerOn = false;
        powerButton.value = "OFF";
        txPacket.POWER = "OFF";
    }
}

function init() {
 
    testWebSocket();
    console.log("init");
    var obj = '{\
        "POWER": "OFF", \
        "SAVE": "0", \
        "MODE": "PULSED", \
        "CURRENT": "0", \
        "PULSEWIDTH": "50",\
        "PULSECOUNT": "0",\
        "CONTINUOUSCLOCKRATE": "1000",\
        "PACKET":"0"\
    }';
    packetNumber = 0;
    powerOn = false;
    powerButton = document.getElementById("Power");
    powerButton.innerHTML = "OFF";
   
    continuousClockRate = document.getElementById("Continuous_clock_rate");
    peakCurrent = document.getElementById("Current");
    pulseWidth = document.getElementById("Pulse_width");
    pulseCount = document.getElementById("Pulse_count");

    peakCurrent.value = 0;
    pulseWidth.value = 50;
    pulseCount.valueAsNumber = 0;
    continuousClockRate.value = 1000;

    document.getElementById("Continuous_clock_value").innerHTML = continuousClockRate.value;
    document.getElementById("Peak_Current").innerHTML = peakCurrent.value;
    document.getElementById("Pulse_width_value").innerHTML = pulseWidth.value;
    document.getElementById("Pulse_count_value").innerHTML = pulseCount.value;


    powerButton = document.getElementById("Power");
    modeManual = document.getElementById("Manual");
    modePulseTrain = document.getElementById("PulseTrain");
    modeClocked = document.getElementById("Clocked");
    modeExternal = document.getElementById("External");
    modePulsed = document.getElementById("Pulsed");

    modeManual.onclick = setModeManual;
    modePulseTrain.onclick = setModePulseTrain;
    modeClocked.onclick = setModeClocked;
    modeExternal.onclick = setModeExternal;
    powerButton.onclick = powerToggle;
    modePulsed.onclick = setModePulsed;

    peakCurrent.onchange = function () {
        if (peakCurrent.valueAsNumber >= 255) {
            peakCurrent.valueAsNumber = 255;
        }
        txPacket.CURRENT = peakCurrent.value;
        document.getElementById("Peak_Current").innerHTML = peakCurrent.value;
        console.log(peakCurrent.value);
        //console.log(JSON.stringify(txPacket.CURRENT));
        //console.log(slider1.value);
    }
    pulseWidth.onchange = function () {
        if (pulseWidth.valueAsNumber >= continuousClockRate.valueAsNumber)
        {
            pulseWidth.valueAsNumber = continuousClockRate.valueAsNumber - 10;
        }
        txPacket.PULSEWIDTH = pulseWidth.value;
        document.getElementById("Pulse_width_value").innerHTML = pulseWidth.value;
        //console.log(JSON.stringify(txPacket.PULSEWIDTH));
    }
    pulseCount.onchange = function () {
        txPacket.PULSECOUNT = pulseCount.value;
        document.getElementById("Pulse_count_value").innerHTML = pulseCount.value;
        //console.log(JSON.stringify(txPacket.PULSECOUNT));
        //console.log(slider2.value);
    }
    continuousClockRate.onchange = function () {
        if (continuousClockRate.valueAsNumber <= pulseWidth.valueAsNumber)
        {
            continuousClockRate.valueAsNumber = pulseWidth.valueAsNumber + 10;
        }
        txPacket.CONTINUOUSCLOCKRATE = continuousClockRate.value;
        document.getElementById("Continuous_clock_value").innerHTML = continuousClockRate.value;
        //console.log(JSON.stringify(txPacket.CONTINUOUSCLOCKRATE));
        //console.log(Continuous_clock_value.value);
    }

    txPacket = JSON.parse(obj);
    setInterval(function () {
        txPacket.PACKET = packetNumber;
        packetNumber++;
        //console.log(packetNumber);
        websocket.send(JSON.stringify(txPacket));
    }, 1000);
}

function testWebSocket() {
    websocket = new WebSocket(wsUri);
    websocket.onopen = function (evt) { onOpen(evt) };
    websocket.onclose = function (evt) { onClose(evt) };
    websocket.onmessage = function (evt) { onMessage(evt) };
    websocket.onerror = function (evt) { onError(evt) };
}

function onOpen(evt) {
    //inputGraph1 = new GraphChart1('GraphChart1');
    //inputGraph2 = new GraphChart2('GraphChart2');
    console.log("onOpen");
}

function onClose(evt) {
    writeToScreen("DISCONNECTED");
}

function onMessage(evt) {
    var json = JSON.parse(evt.data);
    //inputGraph1.update(JSON.stringify(json.INPUT[0]));
    //inputGraph2.update(JSON.stringify(json.INPUT[1]));
    document.getElementById("Current Setting").innerHTML = JSON.stringify(json.INPUT[4]) + " Amps";
    document.getElementById("Temperature").innerHTML = JSON.stringify(json.INPUT[5]) + " C";
    document.getElementById("V5VDC").innerHTML = JSON.stringify(json.INPUT[6]) + " volts";
    document.getElementById("V15VDC").innerHTML = JSON.stringify(json.INPUT[7]) + " volts";


    document.getElementById("ADC0").innerHTML = "ADC0:" + JSON.stringify(json.INPUT[0]);
    document.getElementById("ADC1").innerHTML = "ADC1:" + JSON.stringify(json.INPUT[1]);
    document.getElementById("ADC2").innerHTML = "ADC2:" + JSON.stringify(json.INPUT[2]);
    document.getElementById("ADC3").innerHTML = "ADC3:" + JSON.stringify(json.INPUT[3]);
}

function onError(evt) {
    console.log("onError:" +evt.data);
}

function writeToScreen(message) {
    console.log(message);
}
/*
function GraphChart1(parentId) {
    var smoothie = new SmoothieChart();
    smoothie.streamTo(document.getElementById("INPUT1"));

    var line1 = new TimeSeries();
    smoothie.addTimeSeries(line1);
    this.update = function (data) {
        line1.append(new Date().getTime(),data);
    }.bind(this);
}

function GraphChart2(parentId) {
    var smoothie = new SmoothieChart();
    smoothie.streamTo(document.getElementById("INPUT2"));

    var line1 = new TimeSeries();
    smoothie.addTimeSeries(line1);
    this.update = function (data) {
        line1.append(new Date().getTime(), data);
    }.bind(this);
}
*/
window.addEventListener("load", init, false);
