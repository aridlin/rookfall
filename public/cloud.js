(() => {
  const localLink = "rookfall.cloud.1";
  const localBackup = "rookfall.cloud.before-restore.1";
  const slot = "rookfall.run.1";
  const linked = () => {
    try { return JSON.parse(localStorage.getItem(localLink)) || null; }
    catch { return null; }
  };
  const writeLink = link => localStorage.setItem(localLink, JSON.stringify(link));
  const snapshot = () => ({
    save: localStorage.getItem(slot) || "",
    prefs: Array.from({length: 12}, (_, field) => localStorage.getItem("rookfall.cpp." + field)),
  });
  const legacy = link => Boolean(link && !link.token.includes("."));
  const result = code => {
    const link = linked();
    Module._gameCloudStatus(code, link ? legacy(link) ? 2 : 1 : 0, Number(localStorage.getItem(localBackup) !== null));
  };
  let busy = false, timer = null, dirty = false, lastUpload = -Infinity;

  async function call(op, options) {
    const response = await fetch(new URL("cloud-save", location.href), {
      method: "POST",
      headers: {"Content-Type": "application/json"},
      body: JSON.stringify({op, ...options}),
    });
    if (!response.ok) throw Object.assign(new Error("Cloud save request failed"), {status: response.status});
    return response.json();
  }

  async function task(action, quiet = false, auth = false) {
    if (busy) {
      if (!quiet) result(1);
      return;
    }
    busy = true;
    if (!quiet) result(1);
    try { await action(); }
    catch (error) {
      if (auth && error.status === 409) {
        result(11);
      } else if (error.status === 409) {
        const save = linked();
        if (save) writeLink({...save, restore: true});
        result(5);
      } else if (error.status === 401) {
        if (!auth) localStorage.removeItem(localLink);
        result(auth ? 6 : 9);
      } else result(error.status === 429 ? 12 : error.status === 404 ? 6 : 7);
    } finally {
      busy = false;
      if (dirty) schedule();
    }
  }

  function upload(quiet = false) {
    return task(async () => {
      const current = linked();
      if (!current) { result(0); return; }
      if (current.restore) { result(5); return; }
      const state = snapshot();
      if (!state.save) { result(8); return; }
      const response = await call("upload", {token: current.token, revision: current.revision, snapshot: state});
      writeLink({...current, revision: response.revision});
      lastUpload = performance.now();
      result(3);
    }, quiet);
  }

  function schedule() {
    if (timer !== null) return;
    timer = setTimeout(() => {
      timer = null;
      const save = linked();
      if (!save || save.restore) { dirty = false; return; }
      if (busy) { schedule(); return; }
      dirty = false;
      upload(true);
    }, Math.max(1400, 10000 - (performance.now() - lastUpload)));
  }

  function restoreLocal(data) {
    // Roll back both values if the browser runs out of storage while restoring.
    const before = snapshot();
    localStorage.setItem(localBackup, JSON.stringify(before));
    const set = state => {
      if (state.save) localStorage.setItem(slot, state.save);
      else localStorage.removeItem(slot);
      for (let i=0; i<state.prefs.length; ++i) {
        const key = "rookfall.cpp." + i;
        if (state.prefs[i] === null) localStorage.removeItem(key);
        else localStorage.setItem(key, state.prefs[i]);
      }
    };
    try { set(data); }
    catch (error) { set(before); throw error; }
  }

  function action(kind, username, pin) {
    if (kind === 0) { result(linked()?.restore ? 5 : 0); return; }
    if (kind === 1 || kind === 2) return task(async () => {
      const current = linked();
      if (current && !legacy(current)) { result(2); return; }
      const payload = {username, pin};
      if (kind === 1) {
        const state = snapshot();
        if (legacy(current)) payload.legacy = current.token;
        else if (state.save) payload.snapshot = state;
      }
      const response = await call(kind === 1 ? "register" : "login", payload);
      dirty = false;
      writeLink(response);
      result(response.restore ? 4 : 2);
    }, false, true);
    if (kind === 4) return upload();
    if (kind === 5) return task(async () => {
      const save = linked();
      if (!save) { result(0); return; }
      const record = await call("load", {token: save.token});
      if (!record.snapshot) { result(13); return; }
      restoreLocal(record.snapshot);
      writeLink({token: save.token, revision: record.revision});
      location.reload();
    });
    if (kind === 7) {
      const before = localStorage.getItem(localBackup);
      if (!before) return;
      clearTimeout(timer);
      timer = null;
      dirty = false;
      restoreLocal(JSON.parse(before));
      const save = linked();
      if (save) writeLink({...save, restore: true});
      location.reload();
      return;
    }
    if (kind === 6) {
      if (busy) return;
      clearTimeout(timer);
      timer = null;
      dirty = false;
      const previous = linked();
      localStorage.removeItem(localLink);
      if (previous && !legacy(previous)) call("logout", {token: previous.token}).catch(() => {});
      result(0);
    }
  }

  globalThis.rookCloud = {
    action,
    roomAccount() {
      const token = linked()?.token;
      return typeof token === "string" && /^[a-z0-9_]{3,20}\.[A-Za-z0-9_-]{43}$/.test(token) ? token : "";
    },
    changed() {
      if (!linked()) return;
      dirty = true;
      schedule();
    },
  };
})();
