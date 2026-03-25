const express = require('express');
const multer = require('multer');
const path = require('path');
const fs = require('fs');

const app = express();
const PORT = process.env.PORT || 3000;

// Ensure uploads directory exists
const uploadsDir = path.join(__dirname, 'uploads');
if (!fs.existsSync(uploadsDir)) {
  fs.mkdirSync(uploadsDir, { recursive: true });
}

// Multer storage: always overwrite the same file "latest.jpg"
const storage = multer.diskStorage({
  destination: (req, file, cb) => cb(null, uploadsDir),
  filename: (req, file, cb) => cb(null, 'latest.jpg'),
});
const upload = multer({ storage });

// Serve static files (index.html, index.js, styles)
app.use(express.static(path.join(__dirname, 'public')));

// Serve uploaded images
app.use('/uploads', express.static(uploadsDir));

// POST /upload  — ESP32-CAM sends JPEG here
app.post('/upload', upload.single('image'), (req, res) => {
  if (!req.file) {
    return res.status(400).json({ error: 'No image file received' });
  }
  console.log(`[${new Date().toISOString()}] New image received from ESP32-CAM`);
  res.status(200).json({ message: 'Image uploaded successfully' });
});

// GET /latest-image — browser polls this to know when image was last updated
app.get('/latest-image', (req, res) => {
  const imgPath = path.join(uploadsDir, 'latest.jpg');
  if (!fs.existsSync(imgPath)) {
    return res.status(404).json({ error: 'No image yet' });
  }
  const stats = fs.statSync(imgPath);
  res.json({
    url: `/uploads/latest.jpg`,
    lastModified: stats.mtimeMs,
  });
});

app.listen(PORT, () => {
  console.log(`ESP32-CAM Web Server running on port ${PORT}`);
});