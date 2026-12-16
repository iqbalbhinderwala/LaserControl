/// <reference path="jquery/jquery-2.1.1.min.js" />

$(function () {
    var links = [
    {
        categoryName: "utilities",
//    links : [{uri : "default.htm", label : "Home"},
//        {uri : "AppManager.htm", label : "Apps"},
//        {uri : "FileExplorer.htm", label: "App File Explorer"},
//        {uri : "processes.htm", label : "Processes"},
//        {uri : "SystemPerformance.htm", label : "Performance"},
//        {uri : "debug.htm", label : "Debugging"},
//        {uri : "etwmon.htm", label : "ETW"},
//        {uri : "xperf.htm", label : "Perf Tracing"},
//        {uri : "devicemanager.htm", label : "Devices"},
//        {uri : "wifimanager.htm", label : "Networking" },
//        {uri : "developerApps.htm", label : "Crash Data" }
//        links: [{ uri: "default.htm", label: "DHome" },
        links: [{ uri: "graph.htm", label: "Graph" }
        ]
    }
    ];

    var index;

    var buttons = [{id : "shutdown", label : 'Shutdown', icon :'&#xe7e8'},
    {id : "restart", label : 'Restart', icon :'&#xe72c'},
    {id : "webbHelp", label : 'Help', icon:'&#xe897'}];

    var navigationHtml = '<div id="webbNavigationBar">';
    
    for (index = 0; index < links.length; index++) {
        var categoryGroup = links[index];
        navigationHtml += '<p>' + categoryGroup.categoryName + ' /</p><ul>';
        for (var j = 0; j < categoryGroup.links.length; j++) {
            var link = categoryGroup.links[j];
            if (window.location.pathname.toLowerCase() !== ('/' + link.uri).toLowerCase()) {
                navigationHtml += '<li><a href="' + link.uri + '">' + link.label + '</a></li>'    
            } else {
                navigationHtml += '<li><a class="highlight" href="' + link.uri + '">' + link.label + '</a></li>'
            }
        }
        navigationHtml += '</ul>';
    }   
    
    navigationHtml += '</div>';

    var logoHtml = '<div id="webbHeaderLogo"><img src="/img/logo.png"/></div>';

    var webbIcons = '<div id="webbIconsBar">';
    for (index = 0; index < buttons.length; index++) {
        webbIcons += '<button id="' + buttons[index].id + '" class="textButton"><span class="topButtonIcon symbol">' + buttons[index].icon + '</span>';
        webbIcons += '</br><span>' + buttons[index].label + '</span></button>';
    }
    webbIcons += '</div>';

    var titleBar = '<div id="webbTitleBar"><p id="pageName">' + document.getElementsByTagName("title")[0].innerHTML + '</p></div>';

    $("#commonContent").append(logoHtml + navigationHtml + titleBar + webbIcons);

    $("#restart").bind('click', (function () {
        if (window.confirm("Are you sure you want to restart the target device?")) {
            $.post("/api/control/restart")
            .fail(function () {
                alert("Failed to restart the target device.");
            });
        }
    }));

    $("#shutdown").bind('click', (function () {
        if (window.confirm("Are you sure you want to shutdown the target device? You cannot turn it back on remotely.")) {
            $.post("/api/control/shutdown")
            .fail(function (data, textStatus, error) {
                if (error.status === 501) {
                    alert("Shutdown is not supported!");
                } else {
                    alert("Failed to shutdown!");
                }
            });
        }
    }));

    $("#webbHelp").bind('click', function() {
        window.location.href = 'restdocumentation.htm';
    });
});