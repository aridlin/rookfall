<?php
declare(strict_types=1);

// Shared-host adapter for the same schema and deduplication rules as collector.py.
const BALANCE_BODY_LIMIT = 32768;
const BALANCE_SHARD_LIMIT = 1048576;
const BALANCE_RETENTION = 30 * 86400;

function balanceRequire(bool $condition, int $status = 400): void {
    if (!$condition) reject($status);
}

function balanceInt($value, int $low, int $high): void {
    balanceRequire(is_int($value) && $value >= $low && $value <= $high);
}

function balanceList($value, int $low, int $high): void {
    balanceRequire(is_array($value) && array_is_list($value) &&
        count($value) >= $low && count($value) <= $high);
}

function balanceMask($value, $decoded): void {
    if (is_int($value)) {
        balanceRequire($value >= 0);
        return;
    }
    // JSON_BIGINT_AS_STRING preserves unsigned 64-bit masks. The second decode
    // distinguishes a number literal from a string supplied in its place.
    balanceRequire(is_float($decoded) && is_string($value) &&
        preg_match('/\A[0-9]{19,20}\z/', $value) === 1 &&
        (strlen($value) < 20 || strcmp($value, '18446744073709551615') <= 0));
}

function balanceDecode(string $raw): array {
    balanceRequire(!preg_match('/[^\x00-\x7f]/', $raw));
    $batch = json_decode($raw, true, 16, JSON_THROW_ON_ERROR | JSON_BIGINT_AS_STRING);
    balanceRequire(is_array($batch) && !array_is_list($batch));
    // The schema only uses object keys at the root. Reject duplicate keys that
    // PHP's JSON decoder would otherwise silently collapse.
    preg_match_all('~"(?:[^"\\\\]|\\\\.)*"(\s*:)?~s', $raw, $strings, PREG_SET_ORDER);
    balanceRequire(count(array_filter($strings, static fn($match) => isset($match[1]))) === count($batch));

    $counts = ['active_ms','paused_ms','menu_ms','boss_ms','xp','castles','checks','healed'];
    $vectors = ['pressure'=>2,'damage'=>8,'boss_damage'=>8,'kills'=>8,'enemies'=>5,'received'=>7,'health'=>3];
    $numbers = ['schema'=>[1,1],'rules'=>[1,65535],'synthetic'=>[0,0],'seq'=>[0,10000000],
        'resumed'=>[0,1],'players'=>[1,2],'difficulty'=>[0,20],'starter'=>[-1,6],'stock'=>[0,65535],
        'kit'=>[0,15],'floor'=>[1,10000000],'level'=>[1,1000000000],'build'=>[0,127],'relics'=>[0,4294967295]];
    $choices = ['platform'=>['linux','windows','android','web'],'mode'=>['campaign','endless','sandbox'],
        'outcome'=>['floor','partial','suspend','leave','victory','defeat']];
    $expected = array_merge($counts,array_keys($vectors),array_keys($numbers),array_keys($choices),['game','run','levels','drafts']);
    if (array_key_exists('scope',$batch)) $expected[]='scope';
    if (array_key_exists('player',$batch)) {
        $expected[]='player';
        balanceRequire(is_string($batch['player']) && preg_match('/\A[0-9a-f]{32}\z/',$batch['player']) === 1);
    }
    if (array_key_exists('enemy_combat',$batch)) $expected[]='enemy_combat';
    balanceRequire(count($batch) === count($expected) && !array_diff($expected,array_keys($batch)));
    $scope = array_key_exists('scope',$batch) ? $batch['scope'] : 'party';
    balanceRequire(in_array($scope,['party','guest_choices'],true));
    foreach ($numbers as $name=>[$low,$high]) balanceInt($batch[$name],$low,$high);
    foreach ($choices as $name=>$values) balanceRequire(in_array($batch[$name],$values,true));
    balanceRequire(is_string($batch['game']) && preg_match('/\A[a-zA-Z0-9._+\-]{1,48}\z/',$batch['game']) === 1);
    balanceRequire(is_string($batch['run']) && preg_match('/\A[0-9a-f]{32}\z/',$batch['run']) === 1);
    foreach ($counts as $name) balanceInt($batch[$name],0,$scope==='guest_choices'?0:4294967295);
    foreach ($vectors as $name=>$length) {
        balanceList($batch[$name],$length,$length);
        foreach ($batch[$name] as $value) balanceInt($value,0,$scope==='guest_choices'?0:4294967295);
    }
    if ($scope === 'guest_choices') balanceRequire($batch['players'] === 2);
    if (array_key_exists('enemy_combat',$batch)) {
        balanceRequire($scope === 'party');
        $combat=$batch['enemy_combat'];
        balanceList($combat,16,16);
        foreach ($combat as $row) {
            balanceList($row,3,3);
            foreach ($row as $value) balanceInt($value,0,4294967295);
        }
        balanceRequire(array_sum(array_column($combat,2)) === array_sum($batch['kills']));
        balanceRequire(array_sum(array_column($combat,0)) <= array_sum($batch['damage']));
        balanceRequire(array_sum(array_column($combat,1)) <= array_sum($batch['received']));
    }
    foreach ($batch['boss_damage'] as $index=>$value) balanceRequire($value <= $batch['damage'][$index]);
    balanceRequire(array_sum($batch['kills']) === array_sum($batch['enemies']) && $batch['health'][0] <= $batch['health'][1]);
    balanceList($batch['levels'],0,64);
    foreach ($batch['levels'] as $row) {
        balanceList($row,3,3);
        balanceInt($row[0],1,$batch['level']);
        balanceInt($row[1],-1,4294967295);
        balanceInt($row[2],-2,63);
    }
    balanceList($batch['drafts'],0,64);
    $decoded = json_decode($raw,true,16,JSON_THROW_ON_ERROR);
    foreach ($batch['drafts'] as $i=>$row) {
        balanceList($row,10,11);
        $seat = count($row) === 11 ? $row[10] : 0;
        balanceInt($seat,(int)($scope === 'guest_choices'),$batch['players']-1);
        balanceInt($row[0],1,$scope==='party'&&$seat ? 1000000000 : $batch['level']+1);
        balanceInt($row[1],0,4294967295);
        balanceInt($row[2],0,127);
        balanceInt($row[3],0,4294967295);
        balanceInt($row[4],0,4294967295);
        balanceInt($row[5],0,3);
        balanceInt($row[6],-1,159);
        balanceList($row[7],1,3);
        balanceMask($row[8],$decoded['drafts'][$i][8]);
        balanceMask($row[9],$decoded['drafts'][$i][9]);
        $seen=[];
        foreach ($row[7] as $offer) {
            balanceList($offer,3,3);
            balanceInt($offer[0],0,159);
            balanceRequire(($offer[0]<64 || $offer[0]>=128) && !isset($seen[$offer[0]]));
            balanceInt($offer[1],0,$offer[0]>=128?4294967295:255);
            balanceInt($offer[2],0,2);
            $seen[$offer[0]]=true;
        }
        balanceRequire(in_array($row[5],[0,2],true) ? isset($seen[$row[6]]) : $row[6]===-1);
    }
    ksort($batch);
    return $batch;
}

function balanceRate(string $root, int $now): void {
    state($root.'/rate.json',static function(array &$rate) use ($now): void {
        $minute=intdiv($now,60);
        if (($rate['minute'] ?? -1) !== $minute) {
            $rate=['minute'=>$minute,'key'=>bin2hex(random_bytes(16)),'counts'=>[],'total'=>0];
        }
        $peer=hash_hmac('sha256',$_SERVER['REMOTE_ADDR'] ?? 'unknown',$rate['key']);
        $count=$rate['counts'][$peer] ?? 0;
        if ($count>=60 || $rate['total']>=1200) reject(429);
        $rate['counts'][$peer]=$count+1;
        ++$rate['total'];
    });
}

function balanceRemoveExpired(array &$records, int $cutoff): void {
    foreach ($records as $id=>$row) {
        if ($row[0]<$cutoff) unset($records[$id]);
    }
}

function balanceSweep(string $root, int $now): void {
    state($root.'/sweep.json',static function(array &$sweep) use ($root,$now): void {
        $hour=intdiv($now,3600);
        if (($sweep['hour'] ?? -1)===$hour) return;
        foreach (glob($root.'/batch-*.json') ?: [] as $shard) {
            state($shard,static function(array &$records) use ($now): void {
                balanceRemoveExpired($records,$now-BALANCE_RETENTION);
            });
        }
        $sweep=['hour'=>$hour];
    });
}

function balanceCollect(string $root, string $raw): string {
    $type=strtolower(trim(explode(';',$_SERVER['CONTENT_TYPE'] ?? '')[0]));
    balanceRequire(in_array($type,['text/plain','application/json'],true),415);
    balanceRequire(!isset($_SERVER['HTTP_CONTENT_ENCODING']) && !isset($_SERVER['HTTP_TRANSFER_ENCODING']),415);
    if (!is_dir($root) && !mkdir($root,0700,true) && !is_dir($root)) reject(503);
    $now=time();
    balanceRate($root,$now);
    balanceSweep($root,$now);
    $batch=balanceDecode($raw);
    if ($batch['game'] === 'telemetry-smoke') $batch['synthetic']=1;
    $path=$root.'/batch-'.substr(hash('sha256',$batch['run']),0,2).'.json';
    $id=$batch['run'].':'.$batch['seq'];
    state($path,static function(array &$records) use ($batch,$id,$now): void {
        if (isset($records[$id])) {
            if ($records[$id][1] !== $batch) reject(409);
            return;
        }
        $records[$id]=[$now,$batch];
        // 256 shards cap the batch store at 256 MiB.
        if (strlen(json_encode($records,JSON_THROW_ON_ERROR))>BALANCE_SHARD_LIMIT) reject(503);
    });
    return 'OK';
}
