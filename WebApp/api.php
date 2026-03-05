<?php
/*
 * BINARY LOOP - PHP API Backend
 * Project Architect: Scayar
 * 
 * Endpoints:
 * - GET  ?action=leaderboard  → Returns leaderboard
 * - POST ?action=submit       → Submit score with token verification
 */

header('Content-Type: application/json');
header('Access-Control-Allow-Origin: *');
header('Access-Control-Allow-Methods: GET, POST, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type');

// Handle preflight requests
if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit();
}

// Configuration
define('DATA_FILE', __DIR__ . '/leaderboard.json');
define('SHARED_SALT', 7919);
define('MAX_LEADERBOARD_SIZE', 100);
define('MAX_SCORE_SEARCH', 150000);
define('MAX_LEVEL', 31);

/**
 * Load leaderboard from JSON file
 */
function loadLeaderboard() {
    if (!file_exists(DATA_FILE)) {
        return [];
    }
    
    $content = file_get_contents(DATA_FILE);
    $data = json_decode($content, true);
    
    return is_array($data) ? $data : [];
}

/**
 * Save leaderboard to JSON file
 */
function saveLeaderboard($leaderboard) {
    // Sort by score descending
    usort($leaderboard, function($a, $b) {
        return $b['score'] - $a['score'];
    });
    
    // Limit size
    if (count($leaderboard) > MAX_LEADERBOARD_SIZE) {
        $leaderboard = array_slice($leaderboard, 0, MAX_LEADERBOARD_SIZE);
    }
    
    file_put_contents(DATA_FILE, json_encode($leaderboard, JSON_PRETTY_PRINT));
    return $leaderboard;
}

/**
 * Verify token using brute-force reverse lookup
 * Token = (Score * SALT + Level * 123) % 10000
 */
function verifyToken($token) {
    $numericToken = intval($token);
    
    if ($numericToken < 0 || $numericToken > 9999) {
        return ['valid' => false, 'score' => 0, 'level' => 0];
    }
    
    // Scan all possible score/level combinations
    // Score increments by 100 * level in the game
    for ($lvl = 1; $lvl <= MAX_LEVEL; $lvl++) {
        for ($sc = 0; $sc <= MAX_SCORE_SEARCH; $sc += 50) {
            $hash = ($sc * SHARED_SALT + $lvl * 123) % 10000;
            
            if ($hash === $numericToken) {
                return [
                    'valid' => true,
                    'score' => $sc,
                    'level' => $lvl
                ];
            }
        }
    }
    
    return ['valid' => false, 'score' => 0, 'level' => 0];
}

/**
 * Sanitize user input
 */
function sanitizeInput($input, $maxLength = 50) {
    $input = trim($input);
    $input = htmlspecialchars($input, ENT_QUOTES, 'UTF-8');
    $input = substr($input, 0, $maxLength);
    return $input;
}

/**
 * Check for duplicate submissions (anti-cheat)
 */
function checkDuplicate($leaderboard, $name, $token) {
    foreach ($leaderboard as $entry) {
        // Same token can't be used twice
        if ($entry['token'] === $token && $entry['verified'] === true) {
            return true;
        }
    }
    return false;
}

// Router
$action = isset($_GET['action']) ? $_GET['action'] : '';

switch ($action) {
    case 'leaderboard':
        // GET leaderboard
        $leaderboard = loadLeaderboard();
        usort($leaderboard, function($a, $b) {
            return $b['score'] - $a['score'];
        });
        echo json_encode($leaderboard);
        break;
        
    case 'submit':
        // POST submit score
        if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
            http_response_code(405);
            echo json_encode(['success' => false, 'message' => 'Method not allowed']);
            break;
        }
        
        // Get POST data
        $rawData = file_get_contents('php://input');
        $data = json_decode($rawData, true);
        
        if (!$data) {
            // Try form data
            $data = $_POST;
        }
        
        $name = isset($data['name']) ? sanitizeInput($data['name'], 30) : '';
        $classUnit = isset($data['classUnit']) ? sanitizeInput($data['classUnit'], 20) : '';
        $token = isset($data['token']) ? sanitizeInput($data['token'], 6) : '';
        
        // Validation
        if (empty($name)) {
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => 'الاسم مطلوب / Name is required']);
            break;
        }
        
        if (empty($token)) {
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => 'التوكن مطلوب / Token is required']);
            break;
        }
        
        // Validate token is numeric (4 digits)
        if (!preg_match('/^[0-9]{4}$/', $token)) {
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => 'التوكن يجب أن يكون 4 أرقام / Token must be 4 digits']);
            break;
        }
        
        // Load current leaderboard
        $leaderboard = loadLeaderboard();
        
        // Check for duplicate token (anti-cheat)
        if (checkDuplicate($leaderboard, $name, $token)) {
            http_response_code(400);
            echo json_encode([
                'success' => false, 
                'message' => 'هذا التوكن مستخدم مسبقاً! / Token already used!',
                'verified' => false
            ]);
            break;
        }
        
        // Verify token
        $verification = verifyToken($token);
        
        $finalScore = 0;
        $finalClass = $classUnit ?: 'Agent';
        
        if ($verification['valid']) {
            $finalScore = $verification['score'];
            $finalClass .= ' [L' . $verification['level'] . ']';
        } else {
            // Invalid token = 0 score (anti-cheat)
            $finalScore = 0;
            $finalClass .= ' [UNVERIFIED]';
        }
        
        // Create new entry
        $newEntry = [
            'name' => $name,
            'class' => $finalClass,
            'score' => $finalScore,
            'token' => $token,
            'verified' => $verification['valid'],
            'date' => date('c')
        ];
        
        // Add to leaderboard
        $leaderboard[] = $newEntry;
        $leaderboard = saveLeaderboard($leaderboard);
        
        // Find rank
        $rank = 1;
        foreach ($leaderboard as $entry) {
            if ($entry['token'] === $token && $entry['name'] === $name) {
                break;
            }
            $rank++;
        }
        
        echo json_encode([
            'success' => true,
            'rank' => $rank,
            'score' => $finalScore,
            'level' => $verification['level'],
            'verified' => $verification['valid'],
            'message' => $verification['valid'] 
                ? 'تم التحقق بنجاح! / Verification successful!' 
                : 'توكن غير صالح / Invalid token'
        ]);
        break;
        
    case 'stats':
        // GET statistics
        $leaderboard = loadLeaderboard();
        $totalPlayers = count($leaderboard);
        $verifiedPlayers = count(array_filter($leaderboard, function($e) {
            return $e['verified'] === true;
        }));
        $topScore = $totalPlayers > 0 ? max(array_column($leaderboard, 'score')) : 0;
        
        echo json_encode([
            'totalPlayers' => $totalPlayers,
            'verifiedPlayers' => $verifiedPlayers,
            'topScore' => $topScore
        ]);
        break;
        
    default:
        // API info
        echo json_encode([
            'name' => 'BINARY LOOP API',
            'version' => '12.0',
            'endpoints' => [
                'GET ?action=leaderboard' => 'Get leaderboard',
                'POST ?action=submit' => 'Submit score (name, classUnit, token)',
                'GET ?action=stats' => 'Get statistics'
            ],
            'author' => 'Scayar'
        ]);
        break;
}
?>
