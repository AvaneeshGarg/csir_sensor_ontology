<?php

/*the fetch_history_all.php file.

header('Access-Control-Allow-Origin: *');
header('Content-Type: application/json; charset=utf-8');
error_reporting(E_ALL);
ini_set('display_errors', 1);

// Load configuration
require_once __DIR__ . '/../../ctrl1/config.php';


// Validate required parameters
if (!isset($_GET['sensor_id']) || !isset($_GET['start']) || !isset($_GET['end'])) {
    http_response_code(400);
    echo json_encode([
        "success" => false,
        "message" => "Missing required parameters: sensor_id, start, end"
    ]);
    exit;
}

$sensor_id = preg_replace('/[^\w\-]/', '', $_GET['sensor_id']);
$start_date = $_GET['start'];
$end_date = $_GET['end'];

// Validate date format (basic validation)
if (!strtotime($start_date) || !strtotime($end_date)) {
    http_response_code(400);
    echo json_encode([
        "success" => false,
        "message" => "Invalid date format. Use YYYY-MM-DD"
    ]);
    exit;
}

// Construct Supabase query URL with filters
// Filter by sensor ID and date range
$query_params = "select=id,Temperature(K),humidity(%),receiving_date,sensor_latitude,sensor_longitude";
$filter = "id=eq.$sensor_id&receiving_date=gte.$start_date&receiving_date=lt." . date('Y-m-d', strtotime($end_date . ' +1 day'));

$url = $supabase_url . "?{$query_params}&{$filter}&order=receiving_date.asc&limit=10000";

// Make request to Supabase
$ch = curl_init($url);
curl_setopt($ch, CURLOPT_RETURNTRANSFER, true);
curl_setopt($ch, CURLOPT_HTTPHEADER, [
    "apikey: $supabase_api_key",
    "Authorization: Bearer $supabase_api_key",
    "Content-Type: application/json",
    "Accept: application/json"
]);
curl_setopt($ch, CURLOPT_SSL_VERIFYPEER, true);

$response = curl_exec($ch);
$httpcode = curl_getinfo($ch, CURLINFO_HTTP_CODE);
$curl_error = curl_error($ch);
curl_close($ch);

// Handle errors
if ($response === false || ($httpcode !== 200 && $httpcode !== 206)) {
    http_response_code(500);
    echo json_encode([
        "success" => false,
        "message" => "Failed to fetch data from database",
        "error" => $curl_error ? $curl_error : "HTTP $httpcode"
    ]);
    exit;
}

// Parse response
$data = json_decode($response, true);

if (!is_array($data)) {
    http_response_code(500);
    echo json_encode([
        "success" => false,
        "message" => "Invalid response format from database"
    ]);
    exit;
}

// Transform data to match frontend expectations
$formatted_data = array_map(function($record) {
    return [
        "time" => $record['receiving_date'], // Already in timestamp format (YYYY-MM-DD HH:MM:SS)
        "temperature" => floatval($record['Temperature(K)'] ?? 0),
        "humidity" => floatval($record['humidity(%)'] ?? 0),
        "latitude" => $record['sensor_latitude'] ?? null,
        "longitude" => $record['sensor_longitude'] ?? null,
        "id" => $record['id'] ?? null
    ];
}, $data);

// Return response
echo json_encode([
    "success" => true,
    "sensor_id" => $sensor_id,
    "start_date" => $start_date,
    "end_date" => $end_date,
    "count" => count($formatted_data),
    "parsed" => $formatted_data
]);*/





// fetch_history_all.php - Fixed version with enhanced error handling

header('Access-Control-Allow-Origin: *');
header('Content-Type: application/json; charset=utf-8');
error_reporting(E_ALL);
ini_set('display_errors', 1);
ini_set('log_errors', 1);

// Helper function to send JSON error response
function sendError($code, $message, $details = null) {
    http_response_code($code);
    $response = [
        "success" => false,
        "message" => $message
    ];
    if ($details !== null) {
        $response["error"] = $details;
    }
    echo json_encode($response);
    exit;
}

// Load configuration
$config_path = __DIR__ . '/../../ctrl1/config.php';
if (!file_exists($config_path)) {
    sendError(500, "Configuration file not found", "Expected at: $config_path");
}

try {
    require_once $config_path;
} catch (Exception $e) {
    sendError(500, "Configuration file error", $e->getMessage());
}

// Verify required variables from config
if (!isset($supabase_url)) {
    sendError(500, "Missing Supabase URL in config.php");
}
if (!isset($supabase_api_key)) {
    sendError(500, "Missing Supabase API key in config.php");
}

// Validate required parameters
if (!isset($_GET['sensor_id']) || !isset($_GET['start']) || !isset($_GET['end'])) {
    sendError(400, "Missing required parameters: sensor_id, start, end");
}

$sensor_id = preg_replace('/[^\w\-]/', '', $_GET['sensor_id']);
$start_date = $_GET['start'];
$end_date = $_GET['end'];

// Validate date format (basic validation)
if (!strtotime($start_date) || !strtotime($end_date)) {
    sendError(400, "Invalid date format. Use YYYY-MM-DD");
}

// Construct Supabase query URL with filters
// Filter by sensor ID and date range
$query_params = "select=id,Temperature(K),humidity(%),receiving_date,sensor_latitude,sensor_longitude";
$filter = "id=eq.$sensor_id&receiving_date=gte.$start_date&receiving_date=lt." . date('Y-m-d', strtotime($end_date . ' +1 day'));

$url = $supabase_url . "?{$query_params}&{$filter}&order=receiving_date.asc&limit=10000";

// Log the URL for debugging (remove in production)
error_log("Supabase URL: " . $url);

// Check if cURL is enabled
if (!function_exists('curl_init')) {
    sendError(500, "cURL is not enabled in PHP", "Please enable cURL extension");
}

// Make request to Supabase
$ch = curl_init($url);
if ($ch === false) {
    sendError(500, "Failed to initialize cURL");
}

curl_setopt($ch, CURLOPT_RETURNTRANSFER, true);
curl_setopt($ch, CURLOPT_HTTPHEADER, [
    "apikey: $supabase_api_key",
    "Authorization: Bearer $supabase_api_key",
    "Content-Type: application/json",
    "Accept: application/json"
]);
curl_setopt($ch, CURLOPT_SSL_VERIFYPEER, true);

$response = curl_exec($ch);
$httpcode = curl_getinfo($ch, CURLINFO_HTTP_CODE);
$curl_error = curl_error($ch);
curl_close($ch);

// Handle errors
if ($response === false) {
    error_log("cURL Error: " . $curl_error);
    sendError(500, "Failed to fetch data from database", $curl_error);
}

if ($httpcode !== 200 && $httpcode !== 206) {
    error_log("Supabase HTTP Error: $httpcode - Response: $response");
    sendError(500, "Database returned error", "HTTP $httpcode - Check Supabase configuration");
}

// Parse response
$data = json_decode($response, true);

if ($data === null) {
    error_log("JSON decode error: " . json_last_error_msg());
    sendError(500, "Invalid response format from database", "JSON Error: " . json_last_error_msg());
}

if (!is_array($data)) {
    error_log("Unexpected data type from Supabase: " . gettype($data));
    sendError(500, "Invalid response format from database", "Expected array, got " . gettype($data));
}

// Transform data to match frontend expectations
$formatted_data = array_map(function($record) {
    return [
        "time" => $record['receiving_date'] ?? null,
        "temperature" => isset($record['Temperature(K)']) ? floatval($record['Temperature(K)']) : 0,
        "humidity" => isset($record['humidity(%)']) ? floatval($record['humidity(%)']) : 0,
        "latitude" => $record['sensor_latitude'] ?? null,
        "longitude" => $record['sensor_longitude'] ?? null,
        "id" => $record['id'] ?? null
    ];
}, $data);

// Return response
echo json_encode([
    "success" => true,
    "sensor_id" => $sensor_id,
    "start_date" => $start_date,
    "end_date" => $end_date,
    "count" => count($formatted_data),
    "parsed" => $formatted_data
]);

?>