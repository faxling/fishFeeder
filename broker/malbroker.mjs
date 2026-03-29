import WebSocket from 'ws';


import { WebSocketServer } from 'ws';

const hostname = 'localhost';
// mss7000.com/malmatareRegister
console.log('new wss');
const wss = new WebSocketServer({ port: 3001 });

// mss7000.com/malmatare
console.log('new socketMalmatare');
const socketMalmatare = new WebSocketServer({ port: 3002 });

wss.on('connection', function connection(ws) {
  ws.on('error', console.error);

  ws.on('message', function message(data) {

    socketMalmatare.clients.forEach(function each(client) {
      if (client.readyState === WebSocket.OPEN) {
        console.log("send to client:" + data)
        client.send(data.toString());
      }
    });

    console.log('received: %s', data);
  });

  console.log('server connected');
  ws.send('malmatare Register hos broker');
});

socketMalmatare.on('connection', function connection(ws) {
  ws.on('error', console.error);

  ws.on('message', function message(data) {

    wss.clients.forEach(function each(client) {
      if (client.readyState === WebSocket.OPEN) {
        console.log("send to server:" + data)
        client.send(data.toString());
      }
    });

    console.log('received: %s', data);
  });

  ws.send('socketMalmatare');
  console.log('client connected');
});
