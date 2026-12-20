// -----------------------------------------------------------------
// Ingebouwde webpagina: cijfer + live curve (Chart.js), pollt /data
//
// Bewust in een apart headerbestand: Arduino's automatische
// prototype-scanner (ctags) begrijpt raw strings niet en struikelde
// hier eerder over de JavaScript "async function ..." binnen deze
// HTML-tekst. Bestanden buiten het .ino-tabblad worden door die
// scanner niet gecontroleerd, dus dit lost het probleem definitief op.
// -----------------------------------------------------------------

const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="nl">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Ultrasoon-Slinger &mdash; Live Meting</title>
<script src="https://cdnjs.cloudflare.com/ajax/libs/Chart.js/4.4.1/chart.umd.js"></script>
<style>
  :root{
    --bg:#10161d; --panel:#1a222c; --line:#2c3948;
    --text:#e7edf3; --muted:#7d8ea1; --accent:#4fb0d9; --accent2:#8fe08a;
  }
  body{
    margin:0; background:var(--bg); color:var(--text);
    font-family:"Segoe UI",sans-serif; padding:24px;
  }
  h1{ font-size:18px; margin:0 0 4px; }
  p.sub{ color:var(--muted); font-size:13px; margin:0 0 20px; }
  .waarden{ display:flex; gap:32px; margin-bottom:20px; flex-wrap:wrap; }
  .waarde-blok{ }
  .waarde-label{ font-size:12px; color:var(--muted); margin-bottom:2px; }
  .value{
    font-size:40px; font-weight:700;
    font-family:monospace;
  }
  .value.hc{ color:var(--accent); }
  .value.ir{ color:var(--accent2); }
  .value span{ font-size:18px; color:var(--muted); }
  .panel{
    background:var(--panel); border:1px solid var(--line);
    border-radius:10px; padding:16px; max-width:800px;
  }
  canvas{ max-width:100%; }
</style>
</head>
<body>
<h1>Ultrasoon-Slinger &mdash; Live Meting</h1>
<p class="sub">HC-SR04 (ultrasoon) en Sharp GP2Y0A710K0F (infrarood), elke ~150ms ververst.</p>
<div class="waarden">
  <div class="waarde-blok">
    <div class="waarde-label">HC-SR04 (ultrasoon)</div>
    <div class="value hc" id="waardeHc">-- <span>cm</span></div>
  </div>
  <div class="waarde-blok">
    <div class="waarde-label">Sharp GP2Y0A710K0F (infrarood)</div>
    <div class="value ir" id="waardeIr">-- <span>cm</span></div>
  </div>
</div>
<div class="panel">
  <canvas id="grafiek" height="120"></canvas>
</div>

<script>
const MAX_PUNTEN = 150; // hoeveel punten er in het venster op het scherm blijven

const ctx = document.getElementById('grafiek').getContext('2d');
const chart = new Chart(ctx, {
  type: 'line',
  data: {
    labels: [],
    datasets: [
      {
        label: 'HC-SR04 (cm)',
        data: [],
        borderColor: '#4fb0d9',
        borderWidth: 2,
        pointRadius: 0,
        tension: 0.15
      },
      {
        label: 'Sharp IR (cm)',
        data: [],
        borderColor: '#8fe08a',
        borderWidth: 2,
        pointRadius: 0,
        tension: 0.15
      }
    ]
  },
  options: {
    animation: false,
    scales: {
      x: { display: false },
      y: {
        title: { display:true, text:'cm', color:'#7d8ea1' },
        ticks:{ color:'#7d8ea1' },
        grid:{ color:'#2c3948' }
      }
    },
    plugins: {
      legend: { display:true, labels:{ color:'#e7edf3' } }
    }
  }
});

let teller = 0;

async function haalMetingOp() {
  try {
    const resp = await fetch('/data');
    const json = await resp.json();
    const afstandHc = json.afstand_hc_cm;
    const afstandIr = json.afstand_ir_cm;

    document.getElementById('waardeHc').innerHTML = afstandHc.toFixed(1) + ' <span>cm</span>';
    document.getElementById('waardeIr').innerHTML = afstandIr.toFixed(1) + ' <span>cm</span>';

    chart.data.labels.push(teller++);
    chart.data.datasets[0].data.push(afstandHc);
    chart.data.datasets[1].data.push(afstandIr);

    if (chart.data.labels.length > MAX_PUNTEN) {
      chart.data.labels.shift();
      chart.data.datasets[0].data.shift();
      chart.data.datasets[1].data.shift();
    }
    chart.update();
  } catch (e) {
    // meting gemist: gewoon bij de volgende poging opnieuw proberen
  }
}

setInterval(haalMetingOp, 150);
</script>
</body>
</html>
)HTML";
