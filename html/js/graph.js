// JavaScript source code
///<reference path="http://ajax.aspnetcdn.com/ajax/jQuery/jquery-1.7.2-vsdoc.js" />

var UpdateGraph;
var wsUri = "ws://" + window.location.host + "/websocket/graph.cgi";
var output;
var websocket;

function ShowGraph() {
    $("#ReloadGraph").bind('click', (function () {
        window.confirm("Show Graph");
    }));
}

function GraphChart(parentId) {
    var smoothie = new SmoothieChart();
    smoothie.streamTo(document.getElementById("GraphChartDynamic"));

    var line1 = new TimeSeries();
    
    smoothie.addTimeSeries(line1);
    $(document).ready(function () {
        setWidthFromParent('GraphChartDynamic');
    });
    this.onMessageCallback = function (data) {
        var currentChartTime = new Date();
        line1.append(currentChartTime, data['Data']);
    };
}

function GraphChartRandom(parentId) {

    var smoothie = new SmoothieChart();
    smoothie.streamTo(document.getElementById("GraphChartRandom"));

    var line1 = new TimeSeries();
    var line2 = new TimeSeries();

    // Add a random value to each line every second
    setInterval(function () {
        line1.append(new Date().getTime(), Math.random());
        line2.append(new Date().getTime(), Math.random());
        websocket.send("Ping");
    }, 1000);

    // Add to SmoothieChart
    smoothie.addTimeSeries(line1);
    smoothie.addTimeSeries(line2);

}

function onOpen(evt) {

    websocket.send("WebSocket rocks");
    window.confirm("Connected")
}

function onClose(evt) {
    window.confirm("DISCONNECTED");
}

function onMessage(evt) {
    window.confirm("Message");
}

function onError(evt) {
    window.confirm("Error");
}

$(function () {
    new ShowGraph();
    
    var graphChartRandom = new GraphChartRandom('GRAPHRANDOM');
    var graphChartDynamic = new GraphChart('GRAPHDYNAMIC');
    output = document.getElementById("output");

    websocket = new WebSocket(wsUri);
    websocket.onopen = function (evt) { onOpen(evt) };
    websocket.onclose = function (evt) { onClose(evt) };
    websocket.onmessage = function (evt) { onMessage(evt) };
    websocket.onerror = function (evt) { onError(evt) };
       
});
