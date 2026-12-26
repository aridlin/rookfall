(() => {
  const opening = 1, waiting = 2, connecting = 3, missing = 4, failure = 5, ended = 6, update = 7;
  const taken = 9, timedOut = 10, closed = 11;
  const protocol = 28, frameMs = 1000 / 30, motionRadix = 80802;
  let match = null;

  function status(state, code = 0) { Module._gameRoomStatus(state, code); }

  function post(message, options = {}, endpoint = "room-relay") {
    return fetch(new URL(endpoint, globalThis.document?.baseURI || location.href), {
      method: "POST", headers: {"Content-Type": "text/plain"}, body: protocol + " " + message, ...options,
    }).then(response => {
      if (!response.ok) throw Object.assign(new Error("Room request failed"), {status: response.status});
      return response.text();
    });
  }

  function close(room, state) {
    if (!room || match !== room) return;
    match = null;
    clearTimeout(room.timer);
    for (const request of room.requests) request.abort();
    if (room.token) post(`L ${room.code} ${room.token}`, {keepalive: true}).catch(() => {});
    status(state);
  }

  function roomError(room, error) {
    close(room, error.status === 412 ? update : error.timeout ? timedOut :
      room.token && error.status === 404 ? closed : room.started ? ended :
      room.seat === 0 && error.status === 409 ? taken :
      error.status === 404 || error.status === 409 ? missing : failure);
  }

  // Only authenticated polls and numbered input batches are safe to replay.
  // Keep the original payload until it has a reply, even as new input arrives.
  async function exchange(room, message, endpoint = "room-relay") {
    const deadline = performance.now() + 12000;
    let delay = 100;
    try {
      while (match === room) {
        const request = new AbortController();
        room.requests.add(request);
        const timer = setTimeout(() => request.abort(), 3500);
        try {
          return await post(message, {signal: request.signal}, endpoint);
        } catch (error) {
          if (match !== room || !room.token ||
              (error.status && error.status !== 408 && error.status !== 429 && error.status < 500)) throw error;
          if (performance.now() + delay >= deadline) throw Object.assign(error, {timeout: true});
        } finally {
          clearTimeout(timer);
          room.requests.delete(request);
        }
        if (delay >= 400 && !room.retrying.has(endpoint)) {
          room.retrying.add(endpoint);
          Module._gameRoomRetrying(1);
        }
        await new Promise(resolve => setTimeout(resolve, delay));
        delay = Math.min(800, delay * 2);
      }
      throw new Error("Left room");
    } finally {
      if (match === room && room.retrying.delete(endpoint) && !room.retrying.size) Module._gameRoomRetrying(0);
    }
  }

  function apply(room, reply) {
    if (match !== room) return;
    const [head, ...lines] = reply.trim().split("\n");
    const [kind, code, token, mode, seed, hostName, guestName] = head.split(" ");
    if (!/^[PWABC]$/.test(kind) || !/^\d{6}$/.test(code) || !/^[\w-]{32}$/.test(token))
      throw new Error("Invalid room reply");
    const names = [hostName,guestName].map(name => /^[a-z0-9_]{3,20}$/.test(name || "") ? name : "");
    if (names.some((name, seat) => name !== room.names[seat])) {
      room.names = names;
      Module._gameRoomNamesChanged?.();
    }
    room.code = +code;
    room.token = token;
    if (/^[ABC]$/.test(kind)) {
      Module._gameLobby(kind.charCodeAt(0)-65,room.seat,+mode,+code);
      return;
    }
    if (kind === "W") { status(waiting, room.code); return; }
    if (!room.started) {
      room.started = true;
      room.clock = performance.now();
      Module._gameRoomStart(room.seat, +mode, +seed);
    }
    for (const line of lines) {
      const [tag, ...values] = line.split(" ");
      const data = values.map(Number);
      if (tag === "A" && room.seat === 0 && data.length === 3) {
        if (data[0] === 8) Module._gameQueueRoomMove(1, data[1], data[2]);
        else if (room.events.length < 110) room.events.push([1, ...data]);
      }
      if (tag === "F" && room.seat === 1) {
        const [sequence, ...events] = data;
        if (sequence !== ++room.frames || events.length % 4) throw new Error("Missing match frame");
        for (let i = 0; i < events.length; i += 4) Module._gameRoomBufferAction(...events.slice(i, i + 4));
        if (!Module._gameRoomBufferFrame()) throw new Error("Replay backlog exceeded");
      }
    }
  }

  function advanceHost(room, now) {
    if (!room?.started || room.seat !== 0 || match !== room) return;
    room.carry = Math.min(280, room.carry + Math.max(0, Math.min(now - room.clock, 220)));
    room.clock = now;
    while (room.carry >= frameMs && room.send.length < 90 && match === room) {
      room.carry -= frameMs;
      const batch = room.events.splice(0, 28);
      for (const event of batch) Module._gameRoomAction(...event);
      if (match !== room) return;
      for (let seat = 0; seat < 2; seat++) {
        const sample = Module._gamePopRoomMove(seat);
        if (sample) {
          const motion = [seat, 8, Math.floor(sample / motionRadix), sample % motionRadix];
          batch.push(motion);
          Module._gameRoomAction(...motion);
        }
      }
      room.send.push([++room.frames, ...batch.flat()].join(" "));
      Module._gameRoomTick(); Module._gameRoomTick();
    }
  }

  async function poll(room, message, legacy = null) {
    const start = performance.now();
    try {
      apply(room, await exchange(room, message));
      if (match !== room) return;
      // Batch two simulation frames per request. Polling faster than the
      // host produces frames floods the shared origin even in an empty room.
      const delay = room.started ? Math.max(0, 2 * frameMs - (performance.now() - start)) : 300;
      room.timer = setTimeout(() => {
        advanceHost(room,performance.now());
        if (match !== room) return;
        const data = room.send.splice(0, 32).join("\n");
        const command = !room.started && Module._gameLobbyReady() ? "R" : "P";
        const cursor = room.seat === 0 ? ++room.pollId : room.frames;
        const capacity = room.started && room.seat === 1 ? " " + Math.min(60, Module._gameRoomCapacity()) : "";
        poll(room, `${command} ${room.code} ${room.token} ${cursor}${capacity}` + (data ? "\n" + data : ""));
      }, delay);
    } catch (error) {
      if (legacy && error.status === 400 && match === room) return poll(room, legacy);
      roomError(room,error);
    }
  }

  function open(seat, number, code = -1) {
    if (match) close(match, ended);
    const room = {seat, requests: new Set(), retrying: new Set(), pollId: 0, frames: 0, events: [], send: [], inputs: [],
      sending: false, inputSeq: 0, carry: 0, started: false, names: ["",""]};
    match = room;
    Module._gameRoomNamesChanged?.();
    status(seat === 0 ? opening : connecting, seat === 0 ? 0 : number);
    const command = seat ? "J " + String(number).padStart(6,"0") :
      code < 0 ? "H " + number : `C ${number} ${String(code).padStart(6,"0")}`;
    const account = globalThis.rookCloud?.roomAccount?.();
    poll(room, account ? command + " " + account : command, account ? command : null);
  }

  async function sendGuest(room) {
    if (room.sending || !room.inputs.length || match !== room) return;
    room.sending = true;
    const pending = room.inputs.splice(0,32).map(item=>item.join(" ")).join("\n");
    const message = `I ${room.code} ${room.token} ${++room.inputSeq}\n${pending}`;
    try {
      if (await exchange(room, message, "room-input") !== "OK") throw new Error("Invalid input acknowledgement");
    } catch(error) {
      roomError(room,error);
    } finally {
      room.sending = false;
      if (match === room && room.inputs.length) setTimeout(()=>sendGuest(room),0);
    }
  }

  function input(op, key, value) {
    const room = match;
    if (!room?.started) return;
    if (room.seat === 1) {
      if (op === 5 || op === 6) room.inputs = room.inputs.filter(item=>item[0]!==op);
      if (op === 4) room.inputs = room.inputs.filter(item=>item[0]!==8);
      if (room.inputs.length < 100) room.inputs.push([op,key,value]);
      sendGuest(room);
    } else if (op === 8) {
      Module._gameQueueRoomMove(0, key, value);
    } else {
      if (op === 3 || op === 6) room.events = room.events.filter(item => item[0] !== 0 || item[1] !== op);
      if (room.events.length < 120) room.events.push([0, op, key, value]);
    }
  }

  function pump() {advanceHost(match,performance.now());}

  const leave = () => close(match, ended);
  window.addEventListener("pagehide", leave);
  globalThis.rookRooms = {host: (mode, code) => open(0, mode, code), join: code => open(1, code), input, pump, leave, name: seat => match?.names[seat] || ""};
})();
