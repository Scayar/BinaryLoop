const express = require('express');
const bodyParser = require('body-parser');
const cors = require('cors');
const fs = require('fs');
const path = require('path');

const app = express();
const PORT = 3000;
const DATA_FILE = path.join(__dirname, 'leaderboard.json');

app.use(cors());
app.use(bodyParser.json());
app.use(express.static('public'));

// Load Leaderboard
let leaderboard = [];
if (fs.existsSync(DATA_FILE)) {
    try {
        leaderboard = JSON.parse(fs.readFileSync(DATA_FILE));
    } catch (e) {
        leaderboard = [];
    }
}

// Token Verification Verification (Shared Secret)
// Match ESP32: Token = (Score * 7919 + Level * 123) % 10000
const SHARED_SALT = 7919;

function verifyToken(token) {
    // Brute-force validation to find if the token corresponds to *any* valid score/level combo.
    // Score increments by 100 in the game (100 * level).
    // Max score roughly: 30 levels * ~3000 pts = ~100k. 
    // We scan reasonable range.

    const numericToken = parseInt(token);
    if (isNaN(numericToken)) return { valid: false, score: 0, level: 0 };

    for (let lvl = 1; lvl <= 31; lvl++) { // Up to 31 (Master)
        // Score: In game score += (lvl * 100) approx.
        // Let's scan logical score steps (multiples of 50 or 100)
        for (let sc = 0; sc <= 100000; sc += 50) {
            let hash = (sc * SHARED_SALT + lvl * 123) % 10000;
            // Hash matches?
            if (hash === numericToken) {
                return { valid: true, score: sc, level: lvl };
            }
        }
    }
    return { valid: false, score: 0, level: 0 };
}

// Routes
app.get('/api/leaderboard', (req, res) => {
    // Sort desc
    leaderboard.sort((a, b) => b.score - a.score);
    res.json(leaderboard);
});

app.post('/api/submit', (req, res) => {
    const { name, classUnit, token } = req.body;

    if (!name || !token) {
        return res.status(400).json({ success: false, message: "Missing Name or Token" });
    }

    console.log(`Submission: ${name}, ${token}`);

    const ver = verifyToken(token);
    let finalScore = 0;
    let finalClass = classUnit || "Agent";
    let isSpec = false;

    if (ver.valid) {
        console.log(`> Verified! Score: ${ver.score}, Level: ${ver.level}`);
        finalScore = ver.score;
        finalClass += ` [L${ver.level}]`;
    } else {
        console.log(`> Invalid Token. Generating Demo Score.`);
        // User asked for "No bugs", "Perfect". 
        // Showing "0" for invalid token is the "Correct" behavior against cheaters.
        // But for demonstration if they mess up, let's allow a fallback? 
        // No, user said "NO CHEAT". So invalid token = 0 or rejection.
        // Let's accept it but with 0 score to mark shame.
        finalScore = 0;
        finalClass += " [UNVERIFIED]";
    }

    const newEntry = {
        name: name,
        classUnit: finalClass,
        score: finalScore,
        token: token,
        verified: ver.valid
    };

    leaderboard.push(newEntry);
    leaderboard.sort((a, b) => b.score - a.score);

    if (leaderboard.length > 100) leaderboard = leaderboard.slice(0, 100);

    fs.writeFileSync(DATA_FILE, JSON.stringify(leaderboard, null, 2));

    res.json({ success: true, rank: leaderboard.indexOf(newEntry) + 1, verified: ver.valid });
});

app.listen(PORT, () => {
    console.log(`Server running at http://localhost:${PORT}`);
    console.log(`Data File: ${DATA_FILE}`);
});
