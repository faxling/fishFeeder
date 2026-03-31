
var wsServer;

var wsClient;
// var wsClient2;

function sendutfodra() {
  console.log("utfodra")
  wsClient.send("utfodra")
}

function sendtemp() {
  console.log("temp")
  wsServer.send("22")
}


function initMalmatare() {
  statusCount = 0
  console.log("initMalmatare")
  // wsServer = new WebSocket("ws://mss7000.com//registerMalmatare");
  wsClient = new WebSocket("ws://mss7000.com/malmatare");
  // wsClient2 = new WebSocket("ws://mss7000.com/malmatare");
  wsClient.onclose = function (event) {
    console.log(event)
  }

  wsClient.onopen = function (event) {
    console.log(event)
  }

  wsClient.onmessage = function (event) {
    const msg = JSON.parse(event.data);
    document.getElementById("idMalresp").innerHTML = msg.ph;
    document.getElementById("idMalresp2").innerHTML = msg.temp;
  }


  /*
  wsClient2.onmessage = function (event) {
    document.getElementById("idMalresp2").innerHTML = msg.temp;
  }
    */
  wsServer.onclose = function (event) {
    console.log(event)
  }

  wsServer.onopen = function (event) {
    console.log(event)
  }

  wsServer.onmessage = function (event) {
    console.log(event)
    document.getElementById("idMalServer").innerHTML = event.data;
  }
}
















































