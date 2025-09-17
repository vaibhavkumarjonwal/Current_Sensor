const WebSocket = require('ws');
const express = require('express');
const path = require('path');

const app = express();
const port = process.env.PORT || 3000;

// Serve static files from the current directory
app.use(express.static(__dirname));

// Serve the main page
app.get('/', (req, res) => {
    res.sendFile(path.join(__dirname, 'index.html'));
});

const server = app.listen(port, () => {
    console.log(`Server running at http://localhost:${port}`);
});

// Create a WebSocket server attached to the HTTP server
const wss = new WebSocket.Server({ server });

// Store connected clients
const clients = new Set();

// Handle WebSocket connections
wss.on('connection', (ws) => {
    console.log('New client connected');
    clients.add(ws);

    ws.on('close', () => {
        console.log('Client disconnected');
        clients.delete(ws);
    });
});

// Function to broadcast data to all connected clients
function broadcast(data) {
    clients.forEach(client => {
        if (client.readyState === WebSocket.OPEN) {
            client.send(data.toString());
        }
    });
}

// Create a TCP server to listen for ESP32 data
const net = require('net');
const tcpServer = net.createServer((socket) => {
    console.log('ESP32 connected');

    socket.on('data', (data) => {
        const current = data.toString().trim();
        broadcast(current);
    });

    socket.on('end', () => {
        console.log('ESP32 disconnected');
    });
});

tcpServer.listen(3001, () => {
    console.log('TCP Server listening on port 3001');
});