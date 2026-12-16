// This code is executed before the WASM module is loaded.
// It sets the canvas element that the SDL2 backend will use for rendering.

const RENDER_WIDTH = 320;
const RENDER_HEIGHT = 200;

Module['canvas'] = (function() { 
    const canvas = document.getElementById('canvas');
    // Set the physical size of the canvas to fill the window
    canvas.width = RENDER_WIDTH;
    canvas.height = RENDER_HEIGHT;
    return canvas; 
})();

Module.onRuntimeInitialized = function() {
    // Set the logical, internal rendering resolution.
    // SDL will automatically scale this up to the canvas size.
    Module._screen_init(RENDER_WIDTH, RENDER_HEIGHT);
};

// When the tab is hidden, requestAnimationFrame stops and the game loop freezes.
// Keep the server connection alive by calling net_keepalive() every 3s so the
// server's disconnect timeout doesn't fire.
(function() {
    let keepaliveInterval = null;

    document.addEventListener('visibilitychange', function() {
        if (document.hidden) {
            if (!keepaliveInterval) {
                keepaliveInterval = setInterval(function() {
                    if (Module._net_keepalive) Module._net_keepalive();
                }, 3000);
            }
        } else {
            if (keepaliveInterval) {
                clearInterval(keepaliveInterval);
                keepaliveInterval = null;
            }
        }
    });
})();

const DC_ID = 1; // server is always dc 1 on the client
const CONNECT_TIMEOUT_MS = 10000;

// must match the reasons in net_connfailed
const CONNFAIL_SIGNALING = 0;
const CONNFAIL_WEBRTC = 1;
const CONNFAIL_TIMEOUT = 2;

// the current connection attempt: { ws, pc, dc, timeout, dcopen, closed }
globalThis.gameConnection = null;

// Closes everything belonging to the current connection. Safe to call more than once.
globalThis.disconnectFromGame = function disconnectFromGame() {
    const conn = gameConnection;
    if (!conn)
        return;

    gameConnection = null;
    conn.closed = true;
    clearTimeout(conn.timeout);

    if (Module._netDataChannels && Module._netDataChannels[DC_ID] === conn.dc)
        delete Module._netDataChannels[DC_ID];

    if (conn.dc) {
        conn.dc.onopen = conn.dc.onmessage = conn.dc.onclose = null;
        conn.dc.close();
    }
    if (conn.pc) {
        conn.pc.onicecandidate = conn.pc.onconnectionstatechange = null;
        conn.pc.close();
    }
    if (conn.ws) {
        conn.ws.onopen = conn.ws.onmessage = conn.ws.onerror = conn.ws.onclose = null;
        conn.ws.close();
    }
};

// Call this from the console: connectToGame('localhost', 8080)
globalThis.connectToGame = function connectToGame(ip, port) {
    disconnectFromGame();

    const conn = { ws: null, pc: null, dc: null, timeout: null, dcopen: false, closed: false };
    gameConnection = conn;

    // C tears the connection down via disconnectFromGame
    const fail = (reason, err) => {
        if (conn.closed)
            return;
        if (err)
            console.error("connection failed:", err);
        Module._net_connfailed(reason);
    };

    conn.timeout = setTimeout(() => {
        if (!conn.dcopen)
            fail(CONNFAIL_TIMEOUT);
    }, CONNECT_TIMEOUT_MS);

    try {
        if (location.protocol === 'https:')
            conn.ws = new WebSocket(`wss://${ip}/ws`);
        else
            conn.ws = new WebSocket(`ws://${ip}:${port}`);
    } catch (err) {
        fail(CONNFAIL_SIGNALING, err);
        return;
    }

    conn.ws.onerror = () => fail(CONNFAIL_SIGNALING);
    conn.ws.onclose = () => {
        if (!conn.dcopen)
            fail(CONNFAIL_SIGNALING);
    };

    conn.ws.onopen = async () => {
        console.log("Connected to signaling server. Initiating WebRTC...");

        conn.pc = new RTCPeerConnection({
            iceServers: [{ urls: 'stun:stun.l.google.com:19302' }]
        });

        conn.pc.onicecandidate = (event) => {
            if (event.candidate)
                conn.ws.send(JSON.stringify({ type: 'candidate', candidate: event.candidate }));
        };
        conn.pc.onconnectionstatechange = () => {
            const state = conn.pc.connectionState;
            if (state === 'failed' || state === 'closed')
                fail(CONNFAIL_WEBRTC);
        };

        conn.dc = conn.pc.createDataChannel("doom-channel", {
            ordered: false,
            maxRetransmits: 0
        });

        conn.dc.onopen = () => {
            console.log("WebRTC channel open");
            conn.dcopen = true;
            clearTimeout(conn.timeout);
            if (!Module._netDataChannels) Module._netDataChannels = {};
            Module._netDataChannels[DC_ID] = conn.dc;
            Module._net_set_dc(DC_ID);
        };
        conn.dc.onclose = () => fail(CONNFAIL_WEBRTC);
        conn.dc.onmessage = (event) => {
            const bytes = new Uint8Array(event.data);
            const sp = stackSave();
            const ptr = stackAlloc(bytes.length);
            HEAPU8.set(bytes, ptr);
            Module._net_push_packet(ptr, bytes.length);
            stackRestore(sp);
        };

        try {
            const offer = await conn.pc.createOffer();
            if (conn.closed)
                return;
            await conn.pc.setLocalDescription(offer);
            if (conn.closed)
                return;
            conn.ws.send(JSON.stringify({ type: 'offer', sdp: conn.pc.localDescription }));
        } catch (err) {
            fail(CONNFAIL_WEBRTC, err);
        }
    };

    conn.ws.onmessage = async (event) => {
        if (conn.closed || !conn.pc)
            return;
        try {
            const msg = JSON.parse(event.data);
            if (msg.type === 'answer')
                await conn.pc.setRemoteDescription(new RTCSessionDescription(msg.sdp));
            else if (msg.type === 'candidate')
                await conn.pc.addIceCandidate(new RTCIceCandidate(msg.candidate));
        } catch (err) {
            fail(CONNFAIL_WEBRTC, err);
        }
    };
};