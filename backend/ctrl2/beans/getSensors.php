<?php
header("Access-Control-Allow-Origin: *");
header("Access-Control-Allow-Methods: GET, POST, OPTIONS");
header("Access-Control-Allow-Headers: Content-Type");
header('Content-Type: application/json');

// Static sensor list to mock the API response
// 'DHT11' expected by rtdbms.php
$sensors = [
    [
        "id" => 1,
        "name" => "Environmental Sensor - Lab 1",
        "type" => "DHT11",
        "location" => "Server Room"
    ]
];

echo json_encode($sensors);
?>