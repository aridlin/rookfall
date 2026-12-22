(() => {
  const activeProfile = "rookfall.save-profile.1";
  let profile = 0;
  try {
    const saved = localStorage.getItem(activeProfile);
    if (saved === "1" || saved === "2") profile = Number(saved);
  } catch {}
  const number = profile + 1;
  const localLink = "rookfall.cloud." + number;
  const localBackup = "rookfall.cloud.before-restore." + number;
  const localPending = "rookfall.cloud.pending." + number;
  const slot = "rookfall.run." + number;
  const route = profile === 0 ? "cloud-save" : "cloud-save-" + number;
  const linked = () => {
    try {
      const link = JSON.parse(localStorage.getItem(localLink));
      return typeof link?.token === "string" ? link : null;
    }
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
    globalThis.Module?._gameCloudStatus?.(code, link ? legacy(link) ? 2 : 1 : 0, Number(localStorage.getItem(localBackup) !== null));
  };
  let busy = false, timer = null, dirty = false, retryDelay = 0;
  let checking = false, wasSafe = false, nextCheck = 0;
  try { dirty = localStorage.getItem(localPending) === "1"; } catch {}
  const remember = queued => {
    try {
      if (queued) localStorage.setItem(localPending, "1");
      else localStorage.removeItem(localPending);
    } catch {}
  };

  async function call(op, options, keepalive = false, signal) {
    const response = await fetch(new URL(route, globalThis.document?.baseURI || location.href), {
      method: "POST",
      headers: {"Content-Type": "application/json"},
      body: JSON.stringify({op, format: 9, ...options}),
      keepalive,
      signal,
    });
    if (!response.ok) throw Object.assign(new Error("Cloud save request failed"), {status: response.status});
    return response.json();
  }

  const validPlayer = id => typeof id === "string" && /^[0-9a-f]{32}$/.test(id);
  let identityRequest = false, retryIdentityAt = 0;
  function refreshIdentity(link) {
    if (!link || legacy(link) || validPlayer(link.player) || identityRequest ||
        performance.now() < retryIdentityAt) return;
    identityRequest = true;
    call("identity", {token: link.token}, false, AbortSignal.timeout(3000)).then(({player}) => {
      const current = linked();
      if (current?.token === link.token && validPlayer(player)) writeLink({...current, player});
    }).catch(() => {}).finally(() => {
      identityRequest = false;
      retryIdentityAt = performance.now() + 15000;
    });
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
      if (dirty) schedule(retryDelay);
    }
  }

  function upload(quiet = false, keepalive = false) {
    return task(async () => {
      const current = linked();
      if (!current || current.restore) {
        dirty = false;
        remember(false);
        result(current ? 5 : 0);
        return;
      }
      const state = snapshot();
      if (!state.save) { dirty = false; remember(false); result(8); return; }
      dirty = false;
      remember(true);
      try {
        const response = await call("upload", {token: current.token, revision: current.revision, snapshot: state}, keepalive);
        writeLink({...current, revision: response.revision});
        retryDelay = 0;
        remember(dirty);
        result(3);
      } catch (error) {
        const retryable = !error.status || error.status >= 500 || error.status === 408 || error.status === 429;
        dirty = retryable;
        remember(dirty);
        retryDelay = retryable ? Math.min(60000, retryDelay ? retryDelay * 2 : 5000) : 0;
        throw error;
      }
    }, quiet);
  }

  function schedule(delay = 0) {
    if (busy || timer !== null) return;
    timer = setTimeout(() => {
      timer = null;
      if (dirty) upload(true);
    }, delay);
  }

  function restoreLocal(data, keepPreferences = false) {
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
    try { set(keepPreferences ? {...data, prefs: before.prefs} : data); }
    catch (error) { set(before); throw error; }
  }

  function poll(safe) {
    safe = safe && !document.hidden;
    if (safe && !wasSafe) nextCheck = 0;
    wasSafe = safe;
    if (safe) {
      try {
        if (localStorage.getItem("rookfall.balance.v1") === "1") refreshIdentity(linked());
      } catch {}
    }
    if (!safe || busy || dirty || performance.now() < nextCheck) return checking;
    const current = linked();
    if (!current || current.restore || legacy(current)) return false;
    checking = true;
    nextCheck = performance.now() + 15000;
    const before = JSON.stringify(snapshot());
    task(async () => {
      try {
        const record = await call("load", {token: current.token}, false, AbortSignal.timeout(3000));
        if (!record.snapshot || record.revision <= current.revision) return;
        const live = linked();
        if (live?.token !== current.token || live.revision !== current.revision || live.restore) return;
        if (dirty || JSON.stringify(snapshot()) !== before) {
          writeLink({...live, restore: true});
          result(5);
          return;
        }
        const apply = globalThis.Module?._gameCloudCanApply?.();
        if (document.hidden || !apply) return;
        restoreLocal(record.snapshot, apply === 2);
        writeLink({...live, revision: record.revision});
        globalThis.Module._gameCloudApplied();
        result(3);
      } finally { checking = false; }
    }, true);
    return checking;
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
      if (response.restore && !snapshot().save && !legacy(current)) {
        response.restore = false;
        response.revision = 0;
      }
      dirty = false;
      retryDelay = 0;
      remember(false);
      writeLink(response);
      nextCheck = 0;
      if (!response.restore && response.revision === 0 && snapshot().save) changed();
      result(response.restore ? 4 : 2);
    }, false, true);
    if (kind === 4) return upload();
    if (kind === 5) return task(async () => {
      const save = linked();
      if (!save) { result(0); return; }
      const record = await call("load", {token: save.token});
      if (!record.snapshot) { result(13); return; }
      const apply = globalThis.Module?._gameCloudCanApply?.();
      restoreLocal(record.snapshot, apply === 2);
      dirty = false;
      remember(false);
      writeLink({...save, revision: record.revision, restore: false});
      if (apply) {
        globalThis.Module._gameCloudApplied();
        result(3);
      } else location.reload();
    });
    if (kind === 7) {
      const before = localStorage.getItem(localBackup);
      if (!before) return;
      clearTimeout(timer);
      timer = null;
      dirty = false;
      remember(false);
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
      retryDelay = 0;
      remember(false);
      const previous = linked();
      localStorage.removeItem(localLink);
      if (previous && !legacy(previous)) call("logout", {token: previous.token}).catch(() => {});
      result(0);
    }
  }

  function changed() {
    if (!linked()) return;
    dirty = true;
    remember(true);
    schedule(retryDelay);
  }

  globalThis.rookCloud = {
    action,
    poll,
    profile,
    slot,
    selectProfile(index) {
      if (busy) return false;
      try {
        localStorage.setItem(activeProfile, String(index));
        location.reload();
        return true;
      } catch { return false; }
    },
    backupSetup() {
      try {
        const save = localStorage.getItem(slot);
        if (save) localStorage.setItem("rookfall.setup.backup." + number, save);
        return true;
      } catch { return false; }
    },
    balancePlayerId() {
      const link = linked();
      if (link && !legacy(link)) {
        refreshIdentity(link);
        return validPlayer(link.player) ? link.player : "";
      }
      const key = "rookfall.balance-player.1";
      let id = localStorage.getItem(key);
      if (!validPlayer(id)) {
        id = Array.from(crypto.getRandomValues(new Uint8Array(16)), byte => byte.toString(16).padStart(2,"0")).join("");
        localStorage.setItem(key,id);
      }
      return id;
    },
    roomAccount() {
      const token = linked()?.token;
      return typeof token === "string" && /^[a-z0-9_]{3,20}\.[A-Za-z0-9_-]{43}$/.test(token) ? token : "";
    },
    changed,
  };
  window.addEventListener("online", () => {
    nextCheck = 0;
    if (dirty) { clearTimeout(timer); timer = null; schedule(); }
  });
  window.addEventListener("focus", () => { nextCheck = 0; });
  window.addEventListener("pagehide", () => {
    if (dirty && !busy) upload(true, true);
  });
  if (dirty) schedule();
})();
