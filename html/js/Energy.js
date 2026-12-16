// JavaScript source code
///<reference path="http://ajax.aspnetcdn.com/ajax/jQuery/jquery-1.7.2-vsdoc.js" />

//var WebbRest;
//var RefreshButton;

function RefreshHistory() {
    $("#ReloadHistory").bind('click', (function () {
        window.confirm("Show Energy");
    }));
}

function GraphChartRealTime(parentId) {

    var smoothie = new SmoothieChart({millisPerPixel:1000});
    smoothie.streamTo(document.getElementById("Car energy real time"));
    var line1 = new TimeSeries();
    smoothie.addTimeSeries(line1);
    this.onMessageCallback = function (data) {
        var currentChartTime = new Date();
        line1.append(currentChartTime, data['AnalogValues[0]']);
    };
}

function GraphChartStats(parentId) {

    var smoothie = new SmoothieChart({ millisPerPixel: 100});
    smoothie.streamTo(document.getElementById("Car energy stats"));

    var line1 = new TimeSeries();

    // Add a random value to each line every second
    setInterval(function () {
        line1.append(new Date().getTime(), Math.random());
    }, 1000);

    // Add to SmoothieChart
    smoothie.addTimeSeries(line1);
}

function GraphConnection(callbacks) {
    this.callbacks = callbacks;
    
    var websocketProtocol = (document.location.protocol === 'https:' ? 'wss://' : 'ws://');
    var host = websocketProtocol + window.location.host + '/api/energy/';
    var socket = new WebSocket(host);
    
    socket.onmessage = function (messageEvent) {
        var data = JSON.parse(messageEvent.data);
        this.callbacks.graphCallback(data);
    }.bind(this);

    socket.onerror = function (errorEvent) {
        window.confirm("websocket error");
    };

}

$(function () {

    new RefreshHistory();

    var CarEnergyRT = new GraphChartRealTime('CERT');
    var CarEnergySTS = new GraphChartStats('CESTS');

    new GraphConnection(
        {
            graphCallback: CarEnergyRT.onMessageCallback,
        });
       
});
