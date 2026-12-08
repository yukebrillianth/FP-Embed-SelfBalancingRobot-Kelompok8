// halaman remote, dibuka dari HP
const char HALAMAN_WEB[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Robot</title>
<style>
  body { font-family: Arial, sans-serif; max-width: 600px; margin: auto; padding: 10px; }
  h3 { margin-top: 25px; border-bottom: 1px solid #ccc; }
  #status { padding: 8px; color: white; background: #a22; }
  button { font-size: 16px; padding: 8px 14px; }
  .besar { font-size: 20px; width: 48%; padding: 15px; }
  #tombolStop { background: #c22; color: white; border: none; }
  #pad { width: 250px; height: 250px; border: 1px solid #999; position: relative; background: #f5f5f5; touch-action: none; }
  #titik { position: absolute; width: 30px; height: 30px; margin: -15px; border-radius: 50%; background: #25c; left: 50%; top: 50%; }
  canvas { width: 100%; border: 1px solid #ccc; }
  td input { width: 80px; }
</style>
</head>
<body>

<p id="status">nyambungin...</p>
<p>
  Sudut: <b id="sudut">-</b> derajat &nbsp;
  Kecepatan: <b id="kecepatan">-</b> m/s &nbsp;
  PWM: <b id="pwm">-</b> % &nbsp;
  Baterai: <b id="baterai">-</b> V
</p>
<p>
  <button class="besar" onclick="kirim('/start')">MULAI</button>
  <button class="besar" id="tombolStop" onclick="kirim('/stop')">STOP</button>
</p>
<small>Abis pencet MULAI, berdiriin robotnya. Motor nyala kalau udah tegak 0.5 detik. Spasi = STOP</small>

<h3>Remote</h3>
<div id="pad"><div id="titik"></div></div>
<small>Geser titik biru, atas = maju, kiri kanan = belok. Bisa juga pakai tombol panah keyboard.</small>
<p>
  Kecepatan maks: <input type="range" id="vmaks" min="0.05" max="0.5" step="0.05" value="0.25"> <span id="vmaksTeks"></span> m/s<br>
  Belok maks: <input type="range" id="bmaks" min="20" max="180" step="10" value="90"> <span id="bmaksTeks"></span> derajat/s
</p>

<h3>Grafik sudut (10 detik)</h3>
<canvas id="grafik" width="600" height="150"></canvas>
<small>biru = sudut, oranye = setpoint</small>

<h3>Kalibrasi</h3>
<button onclick="kirim('/nol')">Set posisi sekarang jadi 0</button><br>
<small>Motor harus STOP. Pegang robot tegak pas di titik seimbangnya, terus pencet.</small>

<h3>Parameter</h3>
<table id="tabel"></table>
<button onclick="simpan()">Simpan</button>
<button onclick="resetParam()">Balikin ke awal</button>

<h3>Data</h3>
<a href="/rekaman.csv">Download log (CSV)</a>

<script>
var param = {};
var riwayat = [];
var x = 0, y = 0;
var udahBerhenti = true;

function kirim(url) {
  return fetch(url).catch(function () {});
}

function ambilParameter() {
  fetch('/parameter').then(function (r) { return r.json(); }).then(function (p) {
    param = p;
    var html = '';
    for (var nama in p) {
      html += '<tr><td>' + nama + '</td><td><input id="p_' + nama + '" type="number" step="any" value="' + p[nama] + '"></td></tr>';
    }
    document.getElementById('tabel').innerHTML = html;
  });
}

function simpan() {
  var url = '/parameter?';
  for (var nama in param) {
    url += nama + '=' + document.getElementById('p_' + nama).value + '&';
  }
  kirim(url).then(ambilParameter);
}

function resetParam() {
  if (confirm('Yakin balikin semua parameter ke awal? Robot bakal restart')) {
    kirim('/parameter?reset=1');
  }
}

function updateStatus() {
  fetch('/status').then(function (r) { return r.json(); }).then(function (s) {
    var st = document.getElementById('status');
    if (s.jalan) {
      st.style.background = '#262';
      st.innerHTML = 'Balancing: ' + s.pesan;
    } else if (s.aktif) {
      st.style.background = '#246';
      st.innerHTML = 'Nunggu tegak: ' + s.pesan;
    } else {
      st.style.background = '#a22';
      st.innerHTML = 'Mati: ' + s.pesan;
    }
    document.getElementById('sudut').innerHTML = s.sudut.toFixed(1);
    document.getElementById('kecepatan').innerHTML = s.kecepatan.toFixed(2);
    document.getElementById('pwm').innerHTML = s.pwm.toFixed(0);
    document.getElementById('baterai').innerHTML = s.baterai.toFixed(2);

    riwayat.push([s.ms, s.sudut, s.setpoint]);
    while (riwayat[0][0] < s.ms - 10000) riwayat.shift();
    gambarGrafik();
  }).catch(function () {
    document.getElementById('status').innerHTML = 'Robot nggak nyambung';
  }).finally(function () {
    setTimeout(updateStatus, 150);
  });
}

function gambarGrafik() {
  var c = document.getElementById('grafik');
  var g = c.getContext('2d');
  var W = c.width, H = c.height;
  var akhir = riwayat[riwayat.length - 1][0];
  g.clearRect(0, 0, W, H);
  g.strokeStyle = '#ccc';
  g.beginPath(); g.moveTo(0, H / 2); g.lineTo(W, H / 2); g.stroke();
  var warna = ['', '#25c', '#d80'];
  for (var k = 1; k <= 2; k++) {
    g.strokeStyle = warna[k];
    g.beginPath();
    for (var i = 0; i < riwayat.length; i++) {
      var px = W - (akhir - riwayat[i][0]) / 10000 * W;
      var py = H / 2 - riwayat[i][k] * H / 60;  // atas bawah = 30 derajat
      if (i == 0) g.moveTo(px, py); else g.lineTo(px, py);
    }
    g.stroke();
  }
}

// kirim perintah gerak tiap 100 ms
setInterval(function () {
  var diam = (x == 0 && y == 0);
  if (diam && udahBerhenti) return;
  udahBerhenti = diam;
  var maju = y * document.getElementById('vmaks').value;
  var belok = x * document.getElementById('bmaks').value;
  kirim('/gerak?maju=' + maju.toFixed(3) + '&belok=' + belok.toFixed(1));
}, 100);

// joystick
var pad = document.getElementById('pad');
var titik = document.getElementById('titik');

function geserPad(e) {
  var kotak = pad.getBoundingClientRect();
  var px = (e.clientX - kotak.left) / kotak.width * 2 - 1;
  var py = (e.clientY - kotak.top) / kotak.height * 2 - 1;
  px = Math.max(-1, Math.min(1, px));
  py = Math.max(-1, Math.min(1, py));
  x = -px;  // kiri = belok kiri (positif)
  y = -py;  // atas = maju
  titik.style.left = (px + 1) * 50 + '%';
  titik.style.top = (py + 1) * 50 + '%';
}

function lepasPad() {
  x = 0;
  y = 0;
  titik.style.left = '50%';
  titik.style.top = '50%';
}

pad.onpointerdown = function (e) { pad.setPointerCapture(e.pointerId); geserPad(e); };
pad.onpointermove = function (e) { if (pad.hasPointerCapture(e.pointerId)) geserPad(e); };
pad.onpointerup = lepasPad;
pad.onpointercancel = lepasPad;

// keyboard
var tombol = {};
function updateKeyboard() {
  y = (tombol['ArrowUp'] ? 1 : 0) - (tombol['ArrowDown'] ? 1 : 0);
  x = (tombol['ArrowLeft'] ? 1 : 0) - (tombol['ArrowRight'] ? 1 : 0);
}
document.onkeydown = function (e) {
  if (e.target.type == 'number') return;
  if (e.code == 'Space') { e.preventDefault(); kirim('/stop'); }
  if (e.key.indexOf('Arrow') == 0) { e.preventDefault(); tombol[e.key] = true; updateKeyboard(); }
};
document.onkeyup = function (e) {
  if (e.key.indexOf('Arrow') == 0) { tombol[e.key] = false; updateKeyboard(); }
};
window.onblur = function () { tombol = {}; lepasPad(); };

// slider
function updateSlider() {
  document.getElementById('vmaksTeks').innerHTML = document.getElementById('vmaks').value;
  document.getElementById('bmaksTeks').innerHTML = document.getElementById('bmaks').value;
}
document.getElementById('vmaks').oninput = updateSlider;
document.getElementById('bmaks').oninput = updateSlider;
updateSlider();

ambilParameter();
updateStatus();
</script>
</body>
</html>
)rawliteral";
