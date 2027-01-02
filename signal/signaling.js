const WebSocket = require('ws');
const wss = new WebSocket.Server({ port: 8080 });

let gameServer = null;
const clientMap = new Map(); // clientId -> ws
let nextId = 1;

function islocal(req) {
    const addr = req.socket.remoteAddress;
    if (req.headers['x-forwarded-for'])
        return false;
    return addr === '127.0.0.1' || addr === '::1' || addr === '::ffff:127.0.0.1';
}

wss.on('connection', (ws, req) => {
    ws.on('message', (raw) => {
        const text = raw.toString();
        let msg;
        try { msg = JSON.parse(text); } catch { return; }

        if (msg.type === 'register-server') {
            if (!islocal(req)) {
                console.log(`refused game server from ${req.headers['x-forwarded-for'] || req.socket.remoteAddress}`);
                ws.close();
                return;
            }
            gameServer = ws;
            console.log('game server registered');
            return;
        }

        if (ws === gameServer) {
            const client = clientMap.get(msg.clientId);
            if (client && client.readyState === WebSocket.OPEN)
                client.send(text);
        } else {
            if (!ws.clientId) {
                ws.clientId = nextId++;
                clientMap.set(ws.clientId, ws);
                console.log(`client ${ws.clientId} connected`);
            }
            if (gameServer && gameServer.readyState === WebSocket.OPEN) {
                msg.clientId = ws.clientId;
                gameServer.send(JSON.stringify(msg));
            }
        }
    });

    ws.on('close', () => {
        if (ws === gameServer) {
            gameServer = null;
            console.log('game server disconnected');
        } else if (ws.clientId) {
            clientMap.delete(ws.clientId);
            if (gameServer && gameServer.readyState === WebSocket.OPEN)
                gameServer.send(JSON.stringify({ type: 'client-left', clientId: ws.clientId }));
            console.log(`client ${ws.clientId} disconnected`);
        }
    });
});
