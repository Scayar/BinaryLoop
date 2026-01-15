/**
 * BINARY LOOP - Frontend JavaScript
 * Project Architect: Scayar
 * Version: 11.0
 */

// API URL - Works with PHP backend
const API_URL = '../api.php';

// Navigation
function showSection(id) {
    document.querySelectorAll('section').forEach(sec => {
        sec.classList.remove('active');
        sec.classList.add('hidden');
    });
    
    const active = document.getElementById(id);
    if (active) {
        active.classList.remove('hidden');
        active.classList.add('active');
    }

    if (id === 'leaderboard') {
        loadLeaderboard();
        loadStats();
    }
}

// Load Statistics
async function loadStats() {
    try {
        const res = await fetch(`${API_URL}?action=stats`);
        const data = await res.json();
        
        document.getElementById('totalPlayers').textContent = data.totalPlayers || 0;
        document.getElementById('verifiedPlayers').textContent = data.verifiedPlayers || 0;
        document.getElementById('topScore').textContent = data.topScore || 0;
    } catch (err) {
        console.error('Failed to load stats:', err);
    }
}

// Load Leaderboard
async function loadLeaderboard() {
    const tbody = document.querySelector('#scoreTable tbody');
    tbody.innerHTML = '<tr><td colspan="5" class="loading">DECRYPTING DATA...</td></tr>';

    try {
        const res = await fetch(`${API_URL}?action=leaderboard`);
        const data = await res.json();

        if (!Array.isArray(data) || data.length === 0) {
            tbody.innerHTML = '<tr><td colspan="5" class="empty">NO DATA AVAILABLE</td></tr>';
            return;
        }

        tbody.innerHTML = '';
        data.forEach((entry, index) => {
            const rankClass = index === 0 ? 'gold' : (index === 1 ? 'silver' : (index === 2 ? 'bronze' : ''));
            const verifiedIcon = entry.verified ? '✓' : '✗';
            const verifiedClass = entry.verified ? 'verified' : 'unverified';
            
            const row = document.createElement('tr');
            row.className = rankClass;
            row.innerHTML = `
                <td class="rank">#${index + 1}</td>
                <td class="name">${escapeHtml(entry.name)}</td>
                <td class="unit">${escapeHtml(entry.class || 'Agent')}</td>
                <td class="score">${entry.score}</td>
                <td class="status ${verifiedClass}">${verifiedIcon}</td>
            `;
            tbody.appendChild(row);
        });
    } catch (err) {
        console.error('Failed to load leaderboard:', err);
        tbody.innerHTML = '<tr><td colspan="5" class="error">CONNECTION FAILED</td></tr>';
    }
}

// Escape HTML to prevent XSS
function escapeHtml(text) {
    if (!text) return '';
    const div = document.createElement('div');
    div.textContent = text;
    return div.innerHTML;
}

// Form Validation
function validateToken(token) {
    return /^[0-9]{4}$/.test(token);
}

// Handle Form Submit
document.getElementById('hackForm').addEventListener('submit', async (e) => {
    e.preventDefault();

    const name = document.getElementById('name').value.trim();
    const classUnit = document.getElementById('classUnit').value.trim();
    const token = document.getElementById('token').value.trim();
    const statusDiv = document.getElementById('statusMsg');
    const submitBtn = e.target.querySelector('button[type="submit"]');

    // Validation
    if (!name) {
        showStatus(statusDiv, 'ERROR: Name is required', 'error');
        return;
    }

    if (!validateToken(token)) {
        showStatus(statusDiv, 'ERROR: Token must be 4 digits', 'error');
        return;
    }

    // Disable button during submission
    submitBtn.disabled = true;
    showStatus(statusDiv, 'UPLOADING...', 'loading');

    try {
        const res = await fetch(`${API_URL}?action=submit`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ name, classUnit, token })
        });

        const data = await res.json();

        if (data.success) {
            if (data.verified) {
                showStatus(statusDiv, 
                    `✓ VERIFIED! Score: ${data.score} | Rank: #${data.rank}`, 
                    'success'
                );
            } else {
                showStatus(statusDiv, 
                    '✗ TOKEN INVALID - Score recorded as 0', 
                    'warning'
                );
            }
            
            // Redirect to leaderboard after delay
            setTimeout(() => {
                showSection('leaderboard');
                document.getElementById('hackForm').reset();
                statusDiv.innerHTML = '';
                statusDiv.className = '';
            }, 2500);
        } else {
            showStatus(statusDiv, 'ERROR: ' + (data.message || 'Submission failed'), 'error');
        }

    } catch (err) {
        console.error('Submit error:', err);
        showStatus(statusDiv, 'NETWORK ERROR - Check connection', 'error');
    } finally {
        submitBtn.disabled = false;
    }
});

// Show status message with styling
function showStatus(element, message, type) {
    element.textContent = message;
    element.className = 'status-msg ' + type;
    
    if (type === 'loading') {
        element.innerHTML = `<span class="blink">${message}</span>`;
    }
}

// Token input formatting
document.getElementById('token').addEventListener('input', (e) => {
    // Only allow numbers
    e.target.value = e.target.value.replace(/[^0-9]/g, '');
});

// Initialize on load
document.addEventListener('DOMContentLoaded', () => {
    console.log('BINARY LOOP v11.0 - Frontend Initialized');
    
    // Check if we should show leaderboard (from QR scan with hash)
    if (window.location.hash === '#leaderboard') {
        showSection('leaderboard');
    }
});

// Keyboard shortcuts
document.addEventListener('keydown', (e) => {
    // ESC to go home
    if (e.key === 'Escape') {
        showSection('home');
    }
});
