<?php
header('Content-Type: text/plain');
echo "=== DEBUG: POST Data ===\n";
print_r($_POST);

echo "\n=== DEBUG: Raw Input (php://input) ===\n";
echo file_get_contents('php://input');
echo "\n======================\n";
?>
