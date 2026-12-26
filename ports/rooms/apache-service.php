<?php
declare(strict_types=1);

// Apache/PHP adapter for the same wire format as the development service.
// Install in a versioned directory under public_html/rookfall and route
// room-relay, cloud-slot, and cloud-save to this file.
const PROTOCOL = 29;
const ROOM_LIMIT = 24576;
const CLOUD_LIMIT = 143360;

final class RequestError extends RuntimeException {}

function reject(int $status): void {
    throw new RequestError('', $status);
}

function token(int $length): string {
    return rtrim(strtr(base64_encode(random_bytes($length)), '+/', '-_'), '=');
}

function integer(string $value): int {
    if (!preg_match('/\A-?[0-9]{1,10}\z/', $value)) reject(400);
    return (int)$value;
}

function fields(string $line): array {
    $line = trim($line);
    return $line === '' ? [] : preg_split('/[ \t]+/', $line);
}

function state(string $path, callable $change, bool $readOnly = false) {
    $lock = fopen($path . '.lock', 'c');
    if ($lock === false || !flock($lock, $readOnly ? LOCK_SH : LOCK_EX)) reject(503);
    try {
        $current = is_file($path) ? json_decode(file_get_contents($path), true, 32, JSON_THROW_ON_ERROR) : [];
        $previous = $current;
        $result = $change($current);
        if (!$readOnly && $current !== $previous) {
            $temporary = tempnam(dirname($path), '.rook-');
            if ($temporary === false) reject(503);
            try {
                if (file_put_contents($temporary, json_encode($current, JSON_THROW_ON_ERROR)) === false ||
                    !rename($temporary, $path)) reject(503);
            } finally {
                if (is_file($temporary)) unlink($temporary);
            }
        }
        return $result;
    } finally {
        fclose($lock);
    }
}

function rate(string $root, string $kind, int $limit, int $period, ?string $subject = null): void {
    $key = hash('sha256', $subject ?? ($_SERVER['REMOTE_ADDR'] ?? 'unknown'));
    state($root . '/rate-' . $kind . '-' . $key[0] . '.json',
        function (array &$accounts) use ($key, $limit, $period): void {
            $earliest = time() - $period;
            foreach ($accounts as $id => $history) {
                $accounts[$id] = array_values(array_filter($history, static fn($at) => $at > $earliest));
                if (!$accounts[$id]) unset($accounts[$id]);
            }
            $history = $accounts[$key] ?? [];
            if (count($history) >= $limit) reject(429);
            $history[] = time();
            $accounts[$key] = $history;
        });
}

function roomPath(string $root, int $code): string {
    return $root . '/room-' . ($code % 32) . '.json';
}

function pruneRooms(array &$rooms, int $now): void {
    foreach ($rooms as $code => $room) {
        if ($room['guest'] === '' ? $now - $room['created'] > 180 : $now - min($room['seen']) > 18) {
            unset($rooms[$code]);
        }
    }
}

function replyRoom(array $room, int $code, int $seat): string {
    $stage = $room['guest'] === '' ? 'W' : 'P';
    $ready = $room['ready'] ?? 0;
    if ($stage === 'P' && ($room['protocol'] ?? 3) >= 14 && $ready !== 3) $stage = 'ABC'[$ready];
    $reply = implode(' ', [
        $stage, sprintf('%06d', $code),
        $seat === 0 ? $room['host'] : $room['guest'], $room['mode'], $room['seed']
    ]);
    $names = $room['names'] ?? ['', ''];
    if ($names[0] !== '' || $names[1] !== '') {
        $reply .= ' '.($names[0] ?: '-').' '.($names[1] ?: '-');
    }
    return $reply;
}

function validAction(array $parts): bool {
    if (count($parts) !== 3) return false;
    [$op, $code, $value] = $parts;
    switch ($op) {
        case 1: return $code >= 0 && $code <= 22 && $value >= 0 && $value <= 3;
        case 2: return $code >= 0 && $code < 184 && $value === 0;
        case 11: return $code >= 0 && $code <= 1 && $value > 0 && $value <= 1000000000;
        case 10: return $code >= 0 && $code < 65536 && $value >= 0 && $value < 112;
        case 8: return $code > 0 && $code <= 1000000000 && $value >= 0 && $value < 80802;
        case 9: return $code >= 0 && $code <= 6 && $value > 0 && $value <= 1000000;
        case 7: return $code >= 0 && $code < 10 && $value >= 0 && $value < 5;
        case 3: case 5: case 6: return abs($code) <= 100 && abs($value) <= 100;
        default: return $op === 4 && $code === 0 && $value === 0;
    }
}

function relay(string $root, string $body): string {
    $lines = preg_split('/\r?\n/', rtrim($body, "\r\n"));
    if (!$lines || count($lines) > 85) reject(400);
    $head = fields(array_shift($lines));
    if (count($head) < 3 || !in_array($head[0],['3','4','5','6','7','8','9','10','11','12','13','14','15','16','18','19','20','21','22','23','24','25','26','27','28',(string)PROTOCOL],true)) reject(412);
    $version = (int)$head[0];
    $operation = $head[1];
    if ($version >= 25 && $operation === 'J' && !preg_match('/\A[0-9]{6}\z/', $head[2])) reject(400);
    $number = integer($head[2]);
    $now = time();
    $custom = null;
    if ($operation === 'C' && $version >= 25) {
        if (!preg_match('/\A[0-9]{6}\z/', $head[3] ?? '')) reject(400);
        $custom = (int)$head[3];
        array_splice($head, 3, 1);
    }
    $opening = $custom !== null || in_array($operation, ['H','J'], true);
    $name = '';
    if ($opening) {
        if ($lines || (count($head) !== 3 && !($version >= 10 && count($head) === 4))) reject(400);
        rate($root, 'rooms', 16, 45);
        $name = roomAccountName($root, $head[3] ?? '');
    }
    if ($operation === 'H' || $custom !== null) {
        if ($number < 0 || $number > ($version===3?2:5)) reject(400);
        for ($attempt = 0; $attempt < 8; ++$attempt) {
            $code = $custom ?? random_int(100000, 999999);
            $result = state(roomPath($root, $code), function (array &$rooms) use ($code, $number, $now, $version, $name, $custom): string {
                pruneRooms($rooms, $now);
                if ($custom !== null && isset($rooms[$code])) reject(409);
                if (isset($rooms[$code]) || count($rooms) >= 12) return '';
                $room = ['protocol'=>$version,'mode'=>$number, 'seed'=>random_int(0,4294967295), 'host'=>token(24),
                    'guest'=>'', 'names'=>[$name,''], 'created'=>$now, 'seen'=>[$now,$now], 'frames'=>[], 'inputs'=>[]];
                $rooms[$code] = $room;
                return replyRoom($room, $code, 0);
            });
            if ($result !== '') return $result;
            if ($custom !== null) break;
        }
        reject(503);
    }
    if ($number < ($version >= 25 ? 0 : 100000) || $number > 999999) reject(404);
    return state(roomPath($root, $number), function (array &$rooms) use ($operation, $head, $number, $lines, $now, $version, $name, $body): string {
        pruneRooms($rooms, $now);
        if (!isset($rooms[$number])) reject(404);
        $room =& $rooms[$number];
        if (($room['protocol'] ?? 3) !== $version) reject(412);
        if ($operation === 'J') {
            if ($room['guest'] !== '') reject(409);
            $room['guest'] = token(24);
            $room['names'] = [$room['names'][0] ?? '', $name];
            $room['seen'] = [$now,$now];
            return replyRoom($room, $number, 1);
        }
        $access = $head[3] ?? '';
        if ($access === '') reject(403);
        if (hash_equals($room['host'], $access)) $seat = 0;
        elseif ($room['guest'] !== '' && hash_equals($room['guest'], $access)) $seat = 1;
        else reject(403);
        if ($operation === 'I' && $version>=4 && $seat===1 && count($head)===5) {
            $batch=integer($head[4]);
            $previous=$room['inputSeq'] ?? 0;
            if ($batch<=$previous) return 'OK';
            if ($batch!==$previous+1 || !$lines || count($lines)>32) reject(400);
            foreach ($lines as $line) {
                if (!validAction(array_map('integer',fields($line)))) reject(400);
                $room['inputs'][]=$line;
            }
            if (count($room['inputs'])>140) reject(429);
            $room['inputSeq']=$batch;
            $room['seen'][1]=$now;
            return 'OK';
        }
        if ($operation === 'L' && count($head) === 4 && !$lines) {
            unset($rooms[$number]);
            return 'OK';
        }
        if ($operation === 'R' && $version >= 14 && $room['guest'] !== '' && count($head) === 5 && !$lines) {
            $room['ready'] = ($room['ready'] ?? 0) | (1 << $seat);
            $operation = 'P';
        }
        $capacity = 150;
        if ($version >= 25 && $seat === 1) {
            if ($lines) reject(400);
            if (count($head) === 6) $capacity = integer(array_pop($head));
            if ($capacity < 0 || $capacity > 150) reject(400);
        }
        if ($operation !== 'P' || count($head) !== 5) reject(400);
        $sequence = integer($head[4]);
        if ($sequence < 0) reject(400);
        $room['seen'][$seat] = $now;
        $first = replyRoom($room, $number, $seat);
        if ($room['guest'] === '' || ($version >= 14 && ($room['ready'] ?? 0) !== 3)) return $first;
        $tail = end($room['frames']);
        $last = $tail === false ? 0 : $tail[0];
        if ($seat === 0) {
            // Return the previous reply on retransmission, including any
            // guest actions already drained by that host poll.
            if ($version >= 25) {
                $digest = hash('sha256', $body);
                $poll = $room['hostPoll'] ?? 0;
                if ($sequence === $poll && ($room['hostDigest'] ?? '') === $digest) return $room['hostReply'];
                if ($sequence < 1 || ($poll && $sequence !== $poll + 1)) reject(409);
                if ($last + count($lines) > ($room['guestAck'] ?? 0) + 150) reject(429);
            }
            foreach ($lines as $line) {
                $events = array_map('integer', fields($line));
                if (array_shift($events) !== ++$last || count($events) % 4 || count($events) > 120) reject(400);
                for ($i=0; $i<count($events); $i+=4) {
                    if (($events[$i] !== 0 && $events[$i] !== 1) || !validAction(array_slice($events,$i+1,3))) reject(400);
                }
                $room['frames'][] = [$last, $line];
            }
            $room['frames'] = array_slice($room['frames'], -150);
            $out = [$first];
            foreach ($room['inputs'] as $action) $out[] = 'A ' . $action;
            $room['inputs'] = [];
            $reply = implode("\n", $out);
            if ($version >= 25) {
                $room['hostPoll'] = $sequence;
                $room['hostDigest'] = $digest;
                $room['hostReply'] = $reply;
            }
            return $reply;
        }
        if ($room['frames'] && $sequence < $room['frames'][0][0] - 1) reject(409);
        if ($version >= 25) {
            if ($sequence > $last) reject(400);
            $room['guestAck'] = max($room['guestAck'] ?? 0, $sequence);
        }
        foreach ($lines as $line) {
            if (!validAction(array_map('integer', fields($line)))) reject(400);
            $room['inputs'][] = $line;
        }
        $room['inputs'] = array_slice($room['inputs'], -140);
        $out = [$first];
        foreach ($room['frames'] as [$frame,$line]) {
            if ($frame > $sequence && $frame <= $sequence + $capacity) $out[] = 'F ' . $line;
        }
        return implode("\n", $out);
    });
}

function validatedSnapshot($snapshot): array {
    if (!is_array($snapshot) || !is_string($snapshot['save'] ?? null) || !is_array($snapshot['prefs'] ?? null)) reject(400);
    $hex = $snapshot['save'];
    $prefs = $snapshot['prefs'];
    if (count($prefs) !== 12 || array_keys($prefs) !== range(0,11) || strlen($hex) < 48 ||
        strlen($hex) > 128000 || strlen($hex) % 2 || !ctype_xdigit($hex) || strtolower($hex) !== $hex) reject(400);
    foreach ($prefs as $pref) {
        if ($pref !== null && (!is_string($pref) || !preg_match('/\A-?[0-9]{1,10}\z/', $pref))) reject(400);
    }
    $raw = hex2bin($hex);
    $header = unpack('Vversion/Vsize/Vhash', $raw);
    $known = [0x31504652,0x32504652,0x33504652,0x34504652,0x35504652,0x36504652,0x37504652,0x38504652,0x39504652];
    if ((!in_array($header['version'], $known, true) && ($header['version'] < 1 || $header['version'] > 99)) ||
        (in_array($header['version'], [0x38504652,0x39504652], true) && strlen($raw) < 720) ||
        ($header['version'] === 0x37504652 && strlen($raw) < 500) ||
        ($header['version'] === 0x36504652 && strlen($raw) < 496) ||
        $header['size'] !== strlen($raw) ||
        $header['hash'] !== hexdec(hash('fnv1a32',substr($raw,12)))) reject(400);
    return ['save'=>$hex,'prefs'=>$prefs];
}

function requiredFormat(?array $snapshot): int {
    $prefix = substr($snapshot['save'] ?? '', 0, 8);
    if ($prefix === '52465039') return 9;
    if ($prefix === '52465038') return 8;
    if ($prefix === '52465037') return 7;
    return $prefix === '52465036' ? 6 : ($prefix === '52465035' ? 5 : 4);
}

function hasLifetimeStats(?array $snapshot): bool {
    return requiredFormat($snapshot) >= 5;
}

function compatibleRecord(array $record, array $request): array {
    $version = $request['format'] ?? 4;
    if (!in_array($version, [4,5,6,7,8,9], true) || $version < requiredFormat($record['snapshot'])) reject(412);
    return $record;
}

function preserveLifetimeStats(array $record, array $snapshot): void {
    if (requiredFormat($record['snapshot']) > requiredFormat($snapshot)) reject(412);
}

const ACCOUNT_NAME = '[a-z0-9_]{3,20}';
const ACCOUNT_SESSION = '[A-Za-z0-9_-]{43}';

function accountPath(string $root, string $name): string {
    return $root . '/account-' . hash('sha256', $name) . '.json';
}

function roomAccountName(string $root, string $key): string {
    if (!preg_match('/\A(' . ACCOUNT_NAME . ')\.(' . ACCOUNT_SESSION . ')\z/', $key, $session)) return '';
    $path = accountPath($root, $session[1]);
    if (!is_file($path)) return '';
    $digest = hash('sha256', $session[2]);
    $valid = state($path, static fn(array &$account) => ($account['sessions'][$digest] ?? 0) > time(), true);
    return $valid ? $session[1] : '';
}

function readAccountProfile(array $account, int $profile): array {
    if ($profile === 1) return ['revision'=>$account['revision'], 'snapshot'=>$account['snapshot']];
    return $account['profiles'][$profile] ?? ['revision'=>0, 'snapshot'=>null];
}

function writeAccountProfile(array &$account, int $profile, array $record): void {
    if ($profile === 1) {
        $account['revision'] = $record['revision'];
        $account['snapshot'] = $record['snapshot'];
    } else {
        $account['profiles'][$profile] = $record;
    }
}

function cloudAuthenticate(string $root, array $request, int $profile): array {
    $register = $request['op'] === 'register';
    $name = $request['username'] ?? null;
    $pin = $request['pin'] ?? null;
    if (!is_string($name) || !preg_match('/\A' . ACCOUNT_NAME . '\z/', $name) ||
        !is_string($pin) || !preg_match('/\A[0-9]{4,12}\z/', $pin)) reject(400);
    rate($root, $register ? 'account-create' : 'account-login', $register ? 8 : 20, 600);
    if (!$register) {
        rate($root, 'account-name-' . substr(hash('sha256', $name), 0, 2), 8, 600, $name);
    }
    $path = accountPath($root, $name);
    if (!$register && !is_file($path)) reject(401);
    $space = $register ? disk_free_space($root) : false;
    if ($space !== false && $space < 67108864) reject(503);
    $snapshot = null;
    $legacy = $request['legacy'] ?? null;
    if ($register && $legacy !== null) {
        if ($profile !== 1 || !is_string($legacy) || !preg_match('/\A' . ACCOUNT_SESSION . '\z/', $legacy)) reject(400);
        $snapshot = cloudSave($root, ['op'=>'load', 'token'=>$legacy, 'format'=>9])['snapshot'];
    } elseif ($register && isset($request['snapshot'])) {
        $snapshot = validatedSnapshot($request['snapshot']);
    }
    return state($path, static function (array &$account) use ($register, $name, $pin, $snapshot, $legacy, $profile): array {
        if ($register) {
            if ($account) reject(409);
            $account = ['pin'=>password_hash($pin, defined('PASSWORD_ARGON2ID') ? PASSWORD_ARGON2ID : PASSWORD_DEFAULT),
                        'revision'=>0, 'snapshot'=>null, 'sessions'=>[]];
            if ($snapshot !== null) writeAccountProfile($account, $profile, ['revision'=>1, 'snapshot'=>$snapshot]);
        } elseif (!password_verify($pin, $account['pin'] ?? '')) {
            reject(401);
        }
        $account['player'] ??= bin2hex(random_bytes(16));
        $now = time();
        $account['sessions'] = array_slice(array_filter($account['sessions'], static fn($expiry) => $expiry > $now), -15, null, true);
        $secret = token(32);
        $account['sessions'][hash('sha256', $secret)] = $now + 90 * 86400;
        $revision = readAccountProfile($account, $profile)['revision'];
        return ['token'=>$name . '.' . $secret, 'revision'=>$revision,
                'player'=>$account['player'], 'restore'=>$revision > 0 && (!$register || $legacy !== null)];
    });
}

function accountSave(string $root, array $request, string $name, string $secret, int $profile): array {
    $path = accountPath($root, $name);
    if (!is_file($path)) reject(401);
    $op = $request['op'];
    return state($path, static function (array &$account) use ($request, $op, $secret, $profile): array {
        $session = hash('sha256', $secret);
        if (($account['sessions'][$session] ?? 0) <= time()) reject(401);
        $record = readAccountProfile($account, $profile);
        if ($op === 'identity') {
            $account['player'] ??= bin2hex(random_bytes(16));
            return ['player'=>$account['player']];
        }
        if ($op === 'load') return compatibleRecord($record, $request);
        if ($op === 'logout') {
            unset($account['sessions'][$session]);
            return ['revision'=>$record['revision']];
        }
        if ($op !== 'upload') reject(400);
        if (($request['revision'] ?? null) !== $record['revision']) reject(409);
        $snapshot = validatedSnapshot($request['snapshot'] ?? null);
        preserveLifetimeStats($record, $snapshot);
        $record = ['revision'=>$record['revision']+1, 'snapshot'=>$snapshot];
        writeAccountProfile($account, $profile, $record);
        return ['revision'=>$record['revision']];
    }, $op === 'load');
}

function cloudSave(string $root, array $request, int $profile=1): array {
    $op = $request['op'] ?? '';
    if ($op === 'register' || $op === 'login') return cloudAuthenticate($root, $request, $profile);
    if ($op === 'create' && $profile === 1) {
        rate($root, 'cloud', 5, 600);
        $snapshot = validatedSnapshot($request['snapshot'] ?? null);
        $space = disk_free_space($root);
        if ($space !== false && $space < 67108864) reject(503);
        $key = token(32);
        state($root . '/cloud-' . hash('sha256',$key) . '.json',
            function (array &$record) use ($snapshot): void {
                $record = ['revision'=>1,'snapshot'=>$snapshot];
            });
        return ['token'=>$key,'revision'=>1];
    }
    $key = $request['token'] ?? '';
    if (is_string($key) && preg_match('/\A(' . ACCOUNT_NAME . ')\.(' . ACCOUNT_SESSION . ')\z/', $key, $session)) {
        return accountSave($root, $request, $session[1], $session[2], $profile);
    }
    if ($profile !== 1 || !is_string($key) || !preg_match('/\A[a-zA-Z0-9_-]{43}\z/',$key)) reject(404);
    $path = $root . '/cloud-' . hash('sha256',$key) . '.json';
    if (!is_file($path)) reject(404);
    if ($op === 'load') return state($path, static fn(array &$record) => compatibleRecord($record, $request), true);
    if ($op !== 'upload') reject(400);
    return state($path, function (array &$record) use ($request): array {
        if (($request['revision'] ?? null) !== $record['revision']) reject(409);
        $snapshot = validatedSnapshot($request['snapshot'] ?? null);
        preserveLifetimeStats($record, $snapshot);
        $record = ['revision'=>$record['revision']+1, 'snapshot'=>$snapshot];
        return ['revision'=>$record['revision']];
    });
}

function publicProfileTotals(array $account): array {
    $totals = array_fill(0, 7, 0);
    for ($profile=1; $profile<=3; ++$profile) {
        $snapshot = readAccountProfile($account, $profile)['snapshot'];
        if (!hasLifetimeStats($snapshot) || strlen($snapshot['save']) < 408) continue;
        $data = unpack('Pms/Pcaptures/PcreditedMs/VcreditedCaptures/Vstarted/Vwins/Vdefeats/Vfloor/Vbest',
                       hex2bin(substr($snapshot['save'], 312, 96)));
        $totals[0] += max(0, min(1000000000000000, $data['ms']));
        $totals[1] += $data['started'];
        $totals[2] += $data['wins'];
        $totals[3] += $data['defeats'];
        $totals[4] += max(0, min(1000000000000000, $data['captures']));
        $totals[5] = max($totals[5], min(10000000, $data['floor']));
        $totals[6] = max($totals[6], min(1000000000, $data['best']));
    }
    $totals[0] = intdiv($totals[0], 1000);
    return $totals;
}

function socialWire(string $root, array $fields): string {
    $action = $fields[1] ?? '';
    $expected = ['beat'=>3,'list'=>3,'view'=>4,'publish'=>4,'request'=>4,'accept'=>4,
                 'remove'=>4,'invite'=>5,'dismiss'=>4];
    if (($expected[$action] ?? 0) !== count($fields)) reject(400);
    $token = $fields[2];
    $user = roomAccountName($root, $token);
    if ($user === '' && ($token !== '-' || $action !== 'view')) reject(401);
    if (!in_array($action, ['beat','list'], true)) rate($root, 'social', 48, 600, $user ?: null);
    $target = $fields[3] ?? '';
    if ($action === 'publish') {
        if ($target !== '0' && $target !== '1') reject(400);
    } elseif ($target !== '' && !preg_match('/\A'.ACCOUNT_NAME.'\z/', $target)) reject(400);
    $code = $fields[4] ?? '';
    if ($action === 'invite' && !preg_match('/\A[0-9]{6}\z/', $code)) reject(400);
    $now = time();
    return state($root.'/social-v1.json', static function (array &$social) use ($root,$user,$target,$action,$code,$now): string {
        $connections = $social['connections'] ?? [];
        $presence = $social['presence'] ?? [];
        $sharing = $social['sharing'] ?? [];
        $invites = $social['invites'] ?? [];
        $relation = $connections[$user][$target] ?? '';
        if (in_array($action,['request','accept','remove','invite','dismiss'],true)) {
            if ($target === $user || !is_file(accountPath($root, $target))) reject(404);
        }
        if ($action === 'request' && $relation === '') {
            if (count($connections[$user] ?? []) >= 64 || count($connections[$target] ?? []) >= 64) reject(409);
            $connections[$user][$target] = 'O';
            $connections[$target][$user] = 'I';
        } elseif ($action === 'accept') {
            if ($relation !== 'I' && $relation !== 'F') reject(409);
            $connections[$user][$target] = $connections[$target][$user] = 'F';
        } elseif ($action === 'remove') {
            foreach ([[$user,$target],[$target,$user]] as [$a,$b]) {
                unset($connections[$a][$b], $invites[$a][$b]);
                if (empty($connections[$a])) unset($connections[$a]);
            }
        } elseif ($action === 'publish') {
            if ($target === '1') $sharing[$user] = true;
            else unset($sharing[$user]);
        } elseif ($action === 'invite') {
            if ($relation !== 'F') reject(409);
            $waiting = state(roomPath($root, (int)$code), static function (array &$rooms) use ($code,$user,$now): bool {
                $room = $rooms[(int)$code] ?? [];
                return ($room['names'][0] ?? '') === $user && $room['guest'] === '' && $room['created']+180 > $now;
            }, true);
            if (!$waiting) reject(404);
            $invites[$target][$user] = [$code, $now+180];
        } elseif ($action === 'dismiss') {
            unset($invites[$user][$target]);
        }

        if ($user !== '' && $action !== 'list' && $action !== 'view') $presence[$user] = $now+75;
        if ($action !== 'list' && $action !== 'view') {
            foreach ($invites as $name => $sent) {
                $live = array_filter($sent, static fn($item)=>$item[1]>$now);
                if ($live) $invites[$name] = $live;
                else unset($invites[$name]);
            }
            $social = ['connections'=>$connections,
                       'presence'=>array_filter($presence, static fn($expiry)=>$expiry>$now),
                       'sharing'=>$sharing,'invites'=>$invites];
        }
        if ($action === 'beat') return 'OK';

        $out = ['F '.($user ?: '-').' '.(int)isset($sharing[$user])];
        $contacts = $connections[$user] ?? [];
        ksort($contacts);
        foreach ($contacts as $name => $status) {
            $out[] = "E $status $name ".(int)($status === 'F' && ($presence[$name] ?? 0)>$now);
            $invite = $invites[$user][$name] ?? null;
            if ($status === 'F' && $invite && $invite[1]>$now) $out[] = "E J $name ".$invite[0];
        }
        if ($action === 'view') {
            $account = accountPath($root, $target);
            if (!is_file($account) || ($user !== $target && !isset($sharing[$target]))) {
                $out[] = "P $target 0";
            } else {
                $values = state($account, static fn(array &$account) => publicProfileTotals($account), true);
                $out[] = "P $target 1 ".implode(' ', $values);
            }
        }
        return implode("\n", $out);
    }, $action === 'list' || $action === 'view');
}

function cloudWire(string $root, string $body, int $profile): string {
    $lines = preg_split('/\r?\n/',rtrim($body,"\r\n"));
    $head = fields($lines[0] ?? '');
    $action = $head[0] ?? '';
    if ($action === 'F' && count($lines) === 1) return socialWire($root, $head);
    if ($action === 'A' || $action === 'S') {
        if (count($head) < 3 || count($head) > ($action === 'A' ? 4 : 3)) reject(400);
        if (count($lines) !== 1 && !($action === 'A' && count($head) === 3 && count($lines) === 3)) reject(400);
        $request = ['op'=>$action==='A'?'register':'login', 'username'=>$head[1], 'pin'=>$head[2]];
        if (count($head) === 4) $request['legacy'] = $head[3];
        if (count($lines) === 3) {
            $request['snapshot'] = ['save'=>$lines[1], 'prefs'=>array_map(static fn($v)=>$v==='-'?null:$v,fields($lines[2]))];
        }
        $result = cloudSave($root, $request, $profile);
        return $result['token'].' '.$result['revision'].' '.(int)$result['restore'].' '.$result['player'];
    }
    if ($action === 'I' && count($head) === 2 && count($lines) === 1) {
        return cloudSave($root,['op'=>'identity','token'=>$head[1]],$profile)['player'];
    }
    if ($action === 'X' && count($head) === 2 && count($lines) === 1) {
        return (string)cloudSave($root,['op'=>'logout','token'=>$head[1]],$profile)['revision'];
    }
    if (($action === 'C' && count($head) === 1) || ($action === 'U' && count($head) === 3)) {
        if (count($lines) !== 3) reject(400);
        $prefs = array_map(static fn(string $x) => $x === '-' ? null : $x, fields($lines[2]));
        $request = ['op'=>$action==='C'?'create':'upload','snapshot'=>['save'=>$lines[1],'prefs'=>$prefs]];
        if ($action === 'U') {$request['token']=$head[1];$request['revision']=integer($head[2]);}
        $result = cloudSave($root,$request,$profile);
        return (isset($result['token']) ? $result['token'].' ' : '') . $result['revision'];
    }
    if (!in_array($action, ['R','R5','R6','R7','R8','R9'], true) || count($head) !== 2 || count($lines) !== 1) reject(400);
    $result = cloudSave($root,['op'=>'load','token'=>$head[1],'format'=>$action==='R'?4:(int)$action[1]],$profile);
    $snapshot = $result['snapshot'];
    if ($snapshot === null) return (string)$result['revision'];
    return $result['revision']."\n".$snapshot['save']."\n".implode(' ',array_map(static fn($v)=>$v??'-',$snapshot['prefs']));
}

$route = basename(parse_url($_SERVER['REQUEST_URI'] ?? '', PHP_URL_PATH) ?? '');
$profile = 1;
if (preg_match('/\A(cloud-(?:save|slot))-([23])\z/', $route, $match)) {
    $route = $match[1];
    $profile = (int)$match[2];
}
$json = $route === 'cloud-save';
header('Cache-Control: no-store');
header('X-Content-Type-Options: nosniff');
header('Content-Type: '.($json ? 'application/json' : 'text/plain; charset=us-ascii'));
try {
    if (!in_array($route,['room-relay','room-input','cloud-save','cloud-slot','telemetry-v1'],true)) reject(404);
    if (($_SERVER['REQUEST_METHOD'] ?? '') !== 'POST') {header('Allow: POST');reject(405);}
    if ($json && strtolower(trim(explode(';',$_SERVER['CONTENT_TYPE'] ?? '')[0])) !== 'application/json') reject(415);
    if ($route === 'telemetry-v1') {
        $collector = __DIR__ . '/apache-collector.php';
        require_once is_file($collector) ? $collector : dirname(__DIR__) . '/telemetry/apache-collector.php';
        $body = file_get_contents('php://input',false,null,0,BALANCE_BODY_LIMIT+1);
        if (!$body || strlen($body)>BALANCE_BODY_LIMIT) reject(413);
        umask(0077);
        $telemetry = getenv('ROOKFALL_TELEMETRY_DIR') ?: dirname(__DIR__,3) . '/.rookfall-telemetry';
        echo balanceCollect($telemetry,$body);
        return;
    }
    $limit = in_array($route,['room-relay','room-input'],true) ? ROOM_LIMIT : CLOUD_LIMIT;
    $body = file_get_contents('php://input',false,null,0,$limit+1);
    if (!$body || strlen($body)>$limit) reject(413);
    umask(0077);
    $root = getenv('ROOKFALL_DATA_DIR') ?: dirname(__DIR__,3) . '/.rookfall-service-v3';
    if (!is_dir($root) && !mkdir($root,0700,true) && !is_dir($root)) reject(503);
    if ($route === 'room-relay' || $route === 'room-input') echo relay($root,$body);
    elseif ($route === 'cloud-slot') echo cloudWire($root,$body,$profile);
    else {
        $request = json_decode($body,true,16,JSON_THROW_ON_ERROR);
        if (!is_array($request)) reject(400);
        echo json_encode(cloudSave($root,$request,$profile),JSON_THROW_ON_ERROR);
    }
} catch (RequestError $error) {
    http_response_code($error->getCode());
    if ($route === 'telemetry-v1' && in_array($error->getCode(),[429,503],true)) header('Retry-After: 60');
    if ($json) echo '{}';
} catch (JsonException $error) {
    http_response_code(400);
    if ($json) echo '{}';
} catch (Throwable $error) {
    error_log('Rookfall service: ' . get_class($error));
    http_response_code(503);
    if ($json) echo '{}';
}
