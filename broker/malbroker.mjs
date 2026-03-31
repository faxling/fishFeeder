import WebSocket from 'ws';


import { WebSocketServer } from 'ws';

const hostname = 'localhost';
// mss7000.com/malmatareRegister
console.log('new wss');
const wss = new WebSocketServer({ port: 3001 });

// mss7000.com/malmatare
console.log('new socketMalmatare');
const socketMalmatare = new WebSocketServer({ port: 3002 });
function currentTt() {
  return Math.round((new Date()).getTime() / 1000);
}


var nLastFeedTime = currentTt();
var nFirstFeedTime = currentTt();
var nLastFeedCount = 0
wss.on('connection', function connection(ws) {
  ws.on('error', console.error);
  ws.on('message', function message(data) {

    let msg = JSON.parse(data.toString());
    msg['feedTime'] = nLastFeedTime;
    msg['feedCount'] = nLastFeedCount;
    socketMalmatare.clients.forEach(function each(client) {
      if (client.readyState === WebSocket.OPEN) {
        // Send to clients
        client.send(JSON.stringify(msg));
      }
    });

  });

  console.log('server connected');
  ws.send('{"cmd" : "connected"}');
});

socketMalmatare.on('connection', function connection(ws) {
  ws.on('error', console.error);

  ws.on('message', function message(data) {
    nLastFeedTime = currentTt();
    nLastFeedCount = nLastFeedCount + 1;
    wss.clients.forEach(function each(client) {
      if (client.readyState === WebSocket.OPEN) {
        console.log("send to server:" + data)
        client.send(data.toString());
      }
    });

  });

  ws.send('{"cmd" : "connected"}');
  console.log('client connected');
});
