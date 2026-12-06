(() => {
  const opening = 1, waiting = 2, connecting = 3, missing = 4, failure = 5, ended = 6;
  const protocol = 3;
  let match = null;

  function status(state, code = 0) { Module._gameRoomStatus(state, code); }

  function post(message, options = {}) {
    return fetch(new URL("room-relay", location.href), {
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
    room.abort.abort();
    if (room.token) post(`L ${room.code} ${room.token}`, {keepalive: true}).catch(() => {});
    status(state);
  }

  function apply(room, reply) {
    if (match !== room) return;
    const [head, ...lines] = reply.trim().split("\n");
    const [kind, code, token, mode, seed] = head.split(" ");
    if ((kind !== "P" && kind !== "W") || !/^\d{6}$/.test(code) || !/^[\w-]{32}$/.test(token))
      throw new Error("Invalid room reply");
    room.code = +code;
    room.token = token;
    if (kind === "W") { status(waiting, room.code); return; }
    if (!room.started) {
      room.started = true;
      Module._gameRoomStart(room.seat, +mode, +seed);
    }
    for (const line of lines) {
      const [tag, ...values] = line.split(" ");
      const data = values.map(Number);
      if (tag === "A" && room.seat === 0 && data.length === 3 && room.events.length < 60) room.events.push([1, ...data]);
      if (tag === "F" && room.seat === 1) {
        const [sequence, ...events] = data;
        if (sequence !== ++room.frames || events.length % 4) throw new Error("Missing match frame");
        for (let i = 0; i < events.length; i += 4) Module._gameRoomAction(...events.slice(i, i + 4));
        Module._gameRoomTick();
        Module._gameRoomTick();
      }
    }
  }

  async function poll(room, message) {
    try {
      apply(room, await post(message, {signal: room.abort.signal}));
      if (match !== room) return;
      room.timer = setTimeout(() => {
        let data = room.send.splice(0, 60).join("\n");
        poll(room, `P ${room.code} ${room.token} ${room.frames}` + (data ? "\n" + data : ""));
      }, room.started ? 34 : 320);
    } catch (error) {
      close(room, room.started ? ended : error.status === 404 || error.status === 409 ? missing : failure);
    }
  }

  function open(seat, number) {
    if (match) close(match, ended);
    const room = {seat, abort: new AbortController(), frames: 0, events: [], send: [], carry: 0, started: false};
    match = room;
    status(seat === 0 ? opening : connecting, seat === 0 ? 0 : number);
    poll(room, (seat === 0 ? "H " : "J ") + number);
  }

  function input(op, key, value) {
    const room = match;
    if (!room?.started) return;
    if (room.seat === 1) {
      if (room.send.length < 100) room.send.push(`${op} ${key} ${value}`);
    } else {
      if (op === 3 || op === 6) room.events = room.events.filter(item => item[0] !== 0 || item[1] !== op);
      if (room.events.length < 100) room.events.push([0, op, key, value]);
    }
  }

  function pump(elapsed) {
    const room = match;
    if (!room?.started || room.seat !== 0) return;
    room.carry += Math.max(0, Math.min(elapsed, .10));
    const interval = 1 / 30;
    while (room.carry >= interval && room.send.length < 85) {
      room.carry -= interval;
      const batch = room.events.splice(0, 30);
      room.send.push([++room.frames, ...batch.flat()].join(" "));
      for (const event of batch) Module._gameRoomAction(...event);
      Module._gameRoomTick(); Module._gameRoomTick();
    }
  }

  const leave = () => close(match, ended);
  window.addEventListener("pagehide", leave);
  globalThis.rookRooms = {host: mode => open(0, mode), join: code => open(1, code), input, pump, leave};
})();
