// index.js — runs in the browser
// Polls the server every 60 seconds for the latest image.

const camImage   = document.getElementById('cam-image');
const statusText = document.getElementById('status-text');
const lastUpdated = document.getElementById('last-updated');

let lastModified = 0;   // tracks the timestamp of the image we already show

function setStatus(state, msg) {
  statusText.textContent = msg;
  statusText.className = state;   // 'ok' | 'wait' | 'err'
}

async function refreshImage() {
  try {
    const res = await fetch('/latest-image');

    if (res.status === 404) {
      setStatus('wait', 'Waiting for first image from ESP32-CAM…');
      return;
    }

    if (!res.ok) throw new Error(`Server error: ${res.status}`);

    const data = await res.json();           // { url, lastModified }

    if (data.lastModified !== lastModified) {
      // Add cache-busting query string so the browser re-fetches the file
      camImage.src = `${data.url}?t=${data.lastModified}`;
      lastModified  = data.lastModified;

      const d = new Date(data.lastModified);
      lastUpdated.textContent = `Last updated: ${d.toLocaleTimeString()}`;
      setStatus('ok', '● Live');
    }

  } catch (err) {
    console.error(err);
    setStatus('err', 'Connection error — retrying…');
  }
}

// Run immediately, then every 60 seconds
refreshImage();
setInterval(refreshImage, 60_000);