<?php
// The same-origin endpoint forwards gameplay batches to the write-only collector.
declare(strict_types=1);

header('Cache-Control: no-store');
header('X-Content-Type-Options: nosniff');
header('Content-Type: text/plain; charset=us-ascii');

const MAX_BATCH = 32 * 1024;
if (basename(parse_url($_SERVER['REQUEST_URI'] ?? '', PHP_URL_PATH) ?? '') !== 'telemetry-v1') {
    http_response_code(404);
    exit;
}
if (($_SERVER['REQUEST_METHOD'] ?? '') !== 'POST') {
    header('Allow: POST');
    http_response_code(405);
    exit;
}
$type = strtolower(trim(explode(';', $_SERVER['CONTENT_TYPE'] ?? '')[0]));
if (!in_array($type, ['text/plain', 'application/json'], true) ||
    !in_array(strtolower($_SERVER['HTTP_CONTENT_ENCODING'] ?? 'identity'), ['', 'identity'], true)) {
    http_response_code(415);
    exit;
}
$body = file_get_contents('php://input', false, null, 0, MAX_BATCH + 1);
if ($body === false || $body === '' || strlen($body) > MAX_BATCH) {
    http_response_code(413);
    exit;
}

$context = stream_context_create(['http'=>[
    'method'=>'POST',
    'header'=>"Content-Type: application/json\r\nConnection: close\r\n",
    'content'=>$body,
    'timeout'=>4,
    'follow_location'=>0,
    'ignore_errors'=>true,
]]);
$upstream = @file_get_contents('https://het.aridlin.pl/rookfall/telemetry-v1', false, $context, 0, 64);
$status = 503;
if ($upstream !== false && preg_match('~^HTTP/\S+ (\d{3})\b~', $http_response_header[0] ?? '', $match)) {
    $candidate = (int)$match[1];
    if (in_array($candidate, [200, 400, 409, 413, 415, 429], true)) $status = $candidate;
}
if ($status === 429 || $status === 503) header('Retry-After: 60');
http_response_code($status);
if ($status === 200) echo "OK";
