const API_URL = '/api';

// Navigation
function showSection(id) {
    document.querySelectorAll('section').forEach(sec => {
        sec.classList.remove('active');
        sec.classList.add('hidden');
    });
    const active = document.getElementById(id);
    active.classList.remove('hidden');
    active.classList.add('active');

    if (id === 'leaderboard') {
        loadLeaderboard();
    }
}

// Load Leaderboard
async function loadLeaderboard() {
    const tbody = document.querySelector('#scoreTable tbody');
    tbody.innerHTML = '<tr><td colspan="4">DECRYPTING DATA...</td></tr>';

    try {
        const res = await fetch(`${API_URL}/leaderboard`);
        const data = await res.json();

        tbody.innerHTML = '';
        data.forEach((entry, index) => {
            const row = `
                <tr>
                    <td>#${index + 1}</td>
                    <td>${entry.name}</td>
                    <td>${entry.class}</td>
                    <td style="color:var(--neon-green)">${entry.score}</td>
                </tr>
            `;
            tbody.innerHTML += row;
        });
    } catch (err) {
        tbody.innerHTML = '<tr><td colspan="4" style="color:red">CONNECTION FAILED</td></tr>';
    }
}

// Handle Form Submit
document.getElementById('hackForm').addEventListener('submit', async (e) => {
    e.preventDefault();

    const name = document.getElementById('name').value;
    const className = document.getElementById('className').value;
    const token = document.getElementById('token').value;
    const statusDiv = document.getElementById('statusMsg');

    statusDiv.innerHTML = '<span class="blink">UPLOADING...</span>';
    statusDiv.style.color = 'yellow';

    try {
        const res = await fetch(`${API_URL}/submit`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ name, className, token })
        });

        const data = await res.json();

        if (data.success) {
            statusDiv.innerHTML = `UPLOAD COMPLETE. SCORE: ${data.score}`;
            statusDiv.style.color = 'var(--neon-green)';
            setTimeout(() => {
                showSection('leaderboard');
                document.getElementById('hackForm').reset();
                statusDiv.innerHTML = '';
            }, 2000);
        } else {
            statusDiv.innerHTML = 'ERROR: ' + data.message;
            statusDiv.style.color = 'red';
        }

    } catch (err) {
        statusDiv.innerHTML = 'NETWORK ERROR';
        statusDiv.style.color = 'red';
    }
});
