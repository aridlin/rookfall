(() => {
  const opening = 1, waiting = 2, connecting = 3, missing = 4, failure = 5, ended = 6;
  const protocol = 1;
  let match = null;

  function status(state, code = 0) {
    Module._gameRoomStatus(state, code);
  }

  async function signal(room, op, fields = {}) {
    const response = await fetch(new URL("room-signal", location.href), {
      method: "POST",
      headers: {"Content-Type": "application/json"},
      signal: room.abort.signal,
      body: JSON.stringify({op, code: room.code, token: room.token, ...fields}),
    });
    if (!response.ok) throw Object.assign(new Error("Room signaling failed"), {status: response.status});
    return response.json();
  }

  function close(room, state) {
    if (!room || match !== room) return;
    match = null;
    clearTimeout(room.timer);
    clearTimeout(room.linkTimer);
    clearInterval(room.heartbeat);
    room.abort.abort();
    if (room.token) {
      fetch(new URL("room-signal", location.href), {
        method: "POST",
        headers: {"Content-Type": "application/json"},
        body: JSON.stringify({op: "leave", code: room.code, token: room.token}),
        keepalive: true,
      }).catch(() => {});
    }
    room.channel?.close();
    room.peer?.close();
    status(state);
  }

  function publish(room, data) {
    if (match !== room || room.channel?.readyState !== "open") return false;
    if (room.channel.bufferedAmount > 128 * 1024) {
      close(room, ended);
      return false;
    }
    room.channel.send(JSON.stringify(data));
    return true;
  }

  function inputIsValid(operation, code, value) {
    if (![operation, code, value].every(Number.isInteger)) return false;
    if (operation === 1) return code >= 0 && code <= 22 && value >= 0 && value <= 3;
    if (operation === 2) return code >= 0 && code < 184;
    if (operation === 3 || operation === 5 || operation === 6) return Math.abs(code) <= 100 && Math.abs(value) <= 100;
    return operation === 4 && code === 0 && value === 0;
  }

  function play(room, seat, mode, seed) {
    if (room.started) return;
    room.started = true;
    room.lastHeard = performance.now();
    room.heartbeat = setInterval(() => {
      if (performance.now() - room.lastHeard > 14500) close(room, ended);
      else publish(room, ["beat"]);
    }, 2500);
    clearTimeout(room.timer);
    Module._gameRoomStart(seat, mode, seed);
  }

  function wire(room, channel) {
    room.channel = channel;
    channel.onclose = () => close(room, room.started ? ended : failure);
    channel.onerror = channel.onclose;
    channel.onopen = () => {
      if (room.seat !== 0) return;
      const seed = crypto.getRandomValues(new Uint32Array(1))[0];
      room.seed = seed;
      publish(room, ["hello", protocol, room.mode, seed]);
    };
    channel.onmessage = event => {
      if (match !== room || typeof event.data !== "string" || event.data.length > 8192) return;
      try {
        const [type, arg, more, seed] = JSON.parse(event.data);
        room.lastHeard = performance.now();
        if (type === "bye") { close(room, ended); return; }
        if (type === "beat") return;
        if (!room.started && room.seat === 1 && type === "hello" &&
            arg === protocol && more === room.mode && Number.isInteger(seed) && seed >= 0 && seed <= 0xffffffff) {
          play(room, 1, room.mode, seed);
          publish(room, ["ready", protocol]);
        } else if (!room.started && room.seat === 0 && type === "ready" && arg === protocol) {
          play(room, 0, room.mode, room.seed);
        } else if (room.started && room.seat === 0 && type === "input" && Array.isArray(arg) && inputIsValid(...arg)) {
          if (room.events.length < 100) room.events.push([1, ...arg]);
        } else if (room.started && room.seat === 1 && type === "frame") {
          if (arg !== room.frames + 1 || !Array.isArray(more) || more.length > 100) {
            close(room, ended);
            return;
          }
          ++room.frames;
          for (const event of more) {
            if (Array.isArray(event) && (event[0] === 0 || event[0] === 1) && inputIsValid(...event.slice(1)))
              Module._gameRoomAction(...event);
          }
          Module._gameRoomTick();
          Module._gameRoomTick();
        }
      } catch {
        close(room, failure);
      }
    };
  }

  async function peerFor(room) {
    const response = await fetch(new URL("room-config", location.href), {signal: room.abort.signal});
    if (!response.ok) throw new Error("Room setup unavailable");
    const {iceServers} = await response.json();
    if (match !== room) throw new Error("Room cancelled");
    const peer = new RTCPeerConnection({iceServers});
    room.peer = peer;
    peer.onconnectionstatechange = () => {
      clearTimeout(room.linkTimer);
      if (peer.connectionState === "failed" || peer.connectionState === "closed") close(room, room.started ? ended : failure);
      if (peer.connectionState === "disconnected") room.linkTimer = setTimeout(() => close(room, ended), 7500);
    };
    return peer;
  }

  async function localDescription(peer, description) {
    await peer.setLocalDescription(description);
    if (peer.iceGatheringState !== "complete") {
      await new Promise(resolve => {
        const finish = () => {
          clearTimeout(timer);
          peer.removeEventListener("icegatheringstatechange", change);
          resolve();
        };
        const change = () => {
          if (peer.iceGatheringState === "complete") finish();
        };
        const timer = setTimeout(finish, 5500);
        peer.addEventListener("icegatheringstatechange", change);
      });
    }
    return peer.localDescription.toJSON();
  }

  function newRoom(seat, mode, code) {
    if (match) close(match, ended);
    const room = {seat, mode, code, abort: new AbortController(), frames: 0, events: [], carry: 0, started: false};
    match = room;
    room.timer = setTimeout(() => close(room, ended), seat === 0 ? 175000 : 26000);
    return room;
  }

  async function host(mode) {
    const room = newRoom(0, mode, 0);
    status(opening);
    try {
      const peer = await peerFor(room);
      wire(room, peer.createDataChannel("rookfall", {ordered: true}));
      const offer = await localDescription(peer, await peer.createOffer());
      const info = await signal(room, "create", {mode, offer});
      if (match !== room) return;
      room.code = info.code;
      room.token = info.token;
      status(waiting, room.code);
      while (match === room) {
        const result = await signal(room, "poll");
        if (result.answer) {
          status(connecting, room.code);
          clearTimeout(room.timer);room.timer = setTimeout(() => close(room, failure), 22500);
          await peer.setRemoteDescription(result.answer);
          return;
        }
        await new Promise(resolve => setTimeout(resolve, 400));
      }
    } catch (error) {
      close(room, error.status === 404 ? missing : failure);
    }
  }

  async function join(code) {
    const room = newRoom(1, -1, code);
    status(connecting, code);
    try {
      const info = await signal(room, "claim");
      if (match !== room) return;
      room.token = info.token;
      room.mode = info.mode;
      const peer = await peerFor(room);
      peer.ondatachannel = event => wire(room, event.channel);
      await peer.setRemoteDescription(info.offer);
      const answer = await localDescription(peer, await peer.createAnswer());
      await signal(room, "answer", {answer});
    } catch (error) {
      close(room, error.status === 404 || error.status === 409 ? missing : failure);
    }
  }

  function input(operation, code, value) {
    const room = match;
    if (!room?.started || !inputIsValid(operation, code, value)) return;
    const event = [room.seat, operation, code, value];
    if (room.seat === 1) publish(room, ["input", event.slice(1)]);
    else {
      if (operation === 3 || operation === 5 || operation === 6) room.events = room.events.filter(item => item[0] !== room.seat || item[1] !== operation);
      if (room.events.length < 100) room.events.push(event);
    }
  }

  function pump(elapsed) {
    const room = match;
    if (!room?.started || room.seat !== 0) return;
    room.carry += Math.max(0, Math.min(elapsed, .10));
    const interval = 1 / 30;
    while (room.carry >= interval && match === room) {
      room.carry -= interval;
      const batch = room.events.splice(0, 100);
      if (!publish(room, ["frame", ++room.frames, batch])) return;
      for (const event of batch) Module._gameRoomAction(...event);
      Module._gameRoomTick();
      Module._gameRoomTick();
    }
  }
  function leave() {
    if (!match) return;
    if (match.started) publish(match, ["bye"]);
    close(match, ended);
  }
  window.addEventListener("pagehide", leave);
  globalThis.rookRooms = {host, join, input, pump, leave};
})();
