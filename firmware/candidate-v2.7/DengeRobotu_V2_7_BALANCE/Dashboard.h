#pragma once
#include <Arduino.h>
const char DASHBOARD[] PROGMEM = R"DASH(
<!DOCTYPE html><html lang="tr"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Denge Robotu | Kontrol</title><style>
:root{color-scheme:dark;--bg:#0a1019;--panel:#121d2c;--line:#26384c;--text:#e5edf5;--muted:#98aec1;--cyan:#43d9d0;--blue:#76a9fa;--amber:#ffcb73;--red:#ff717e}*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:14px system-ui,-apple-system,Segoe UI,sans-serif}main{max-width:1280px;margin:auto;padding:20px}header{display:flex;justify-content:space-between;gap:14px;align-items:center;margin-bottom:16px}h1{font-size:clamp(22px,4vw,32px);margin:0}h2{font-size:16px;margin:0 0 14px}p{line-height:1.5}small,.muted{color:var(--muted)}.eyebrow{color:var(--cyan);font-size:11px;letter-spacing:.13em;font-weight:700}.badge{border:1px solid var(--line);padding:8px 12px;border-radius:999px;white-space:nowrap;font-weight:700}.good{color:var(--cyan)}.bad{color:var(--red)}.warn{color:var(--amber)}.notice{background:#261e13;border:1px solid #644c28;color:#ffdb9b;border-radius:12px;padding:12px 15px;margin-bottom:14px}.grid{display:grid;grid-template-columns:repeat(12,1fr);gap:12px}.card{background:var(--panel);border:1px solid var(--line);border-radius:14px;padding:16px;min-width:0}.metric{grid-column:span 3}.metric strong{font-size:clamp(24px,4vw,35px);display:block;font-variant-numeric:tabular-nums;letter-spacing:-1px;margin:7px 0}.wide{grid-column:span 8}.side{grid-column:span 4}.half{grid-column:span 6}.full{grid-column:span 12}.chart{width:100%;height:225px;display:block}.legend{display:flex;gap:15px;flex-wrap:wrap;font-size:12px;color:var(--muted)}.dot{display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:5px}.controls{display:flex;flex-wrap:wrap;gap:8px;margin:10px 0}.fields{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}label{display:block;color:var(--muted);font-size:12px}input,select,button{font:inherit;border:1px solid var(--line);border-radius:8px;padding:10px;background:#0b1420;color:var(--text)}input[type=number],select{width:100%;margin-top:4px}input[type=checkbox]{accent-color:var(--cyan);vertical-align:middle}button{cursor:pointer;font-weight:650;min-height:40px}button:hover{border-color:var(--cyan)}button:disabled{opacity:.35;cursor:not-allowed}button.primary{background:#145451;border-color:#287f78}button.stop{background:#742936;border-color:#c34b58;min-width:140px;font-size:16px}button.stop:hover{background:#a13b4a}.rows{display:grid;grid-template-columns:1fr auto;gap:7px 10px;font-variant-numeric:tabular-nums}.rows span:nth-child(odd){color:var(--muted)}.rows span:nth-child(even){text-align:right;min-width:0;overflow-wrap:anywhere}.rows{grid-template-columns:minmax(0,1fr) minmax(0,1.35fr)}.statusline{padding:10px 0;min-height:42px;word-break:break-word}.bar{height:5px;background:#243448;border-radius:8px;overflow:hidden;margin:8px 0}.bar div{background:var(--cyan);height:100%;width:0%}.motorrow{display:grid;grid-template-columns:1fr 1fr 1fr;gap:7px;align-items:center;margin:7px 0}.motorrow button{padding:8px}.sticky{position:sticky;top:0;z-index:3;background:var(--bg);padding:7px 0;margin-bottom:8px;display:flex;gap:10px;justify-content:space-between;align-items:center;border-bottom:1px solid var(--line)}details summary{cursor:pointer;color:var(--cyan)}@media(max-width:850px){.wide,.side,.half{grid-column:span 12}.metric{grid-column:span 6}main{padding:12px}}@media(max-width:400px){.fields{grid-template-columns:1fr 1fr}.card{padding:12px}header{align-items:flex-start;flex-direction:column}}
.controls .active{background:#174d49;border-color:var(--cyan);color:white}
.modes{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
.modes button{flex:1;letter-spacing:.04em} #modeInfo{margin-bottom:0}
#state{display:inline-block;font-size:12px}.chart{margin-bottom:7px}
#conn{font-size:12px}.fields{grid-template-columns:repeat(4,minmax(0,1fr))}
input[disabled],select[disabled]{opacity:.65} .rows{font-size:13px}
#apiMsg{min-height:24px;color:var(--amber)} #modeInfo{line-height:1.45}
@media(max-width:620px){.fields{grid-template-columns:1fr 1fr}button.stop{min-width:104px}#flags{display:block;margin:4px}#state{font-size:10px}.modes button{font-size:12px;padding:9px 6px}.sticky{gap:5px}}
[hidden]{display:none!important}.modes button{white-space:nowrap;min-height:44px}
#helm{scroll-margin-top:78px;background:linear-gradient(125deg,#122a35 0%,#121d2c 47%);border-color:#296061}
#helm h2{font-size:19px;margin:0}.helmTop,.meter,.split{display:flex;align-items:center;justify-content:space-between;gap:8px}
.helmTop{padding-bottom:12px;border-bottom:1px solid #2b424f;margin-bottom:12px}
.helmTop .badge{font-size:11px;letter-spacing:.06em}
.console{display:grid;grid-template-columns:minmax(225px,1fr) minmax(275px,1.2fr) minmax(225px,1fr);gap:24px;align-items:center}
#pad{--accent:#55e1cd;position:relative;display:grid;place-items:center;justify-self:center;width:min(100%,clamp(210px,34vh,300px));aspect-ratio:1;border-radius:50%;touch-action:none;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none;background:radial-gradient(circle,#233f50 0 10%,transparent 10% 25%,#36556b 25% 25.6%,transparent 26% 37%,#36556b 37% 37.6%,transparent 38%),linear-gradient(transparent 49.7%,#456680 50%,transparent 50.3%),linear-gradient(90deg,transparent 49.7%,#456680 50%,transparent 50.3%),#0a1927;border:2px solid #39576e;box-shadow:inset 0 0 27px #030d19;cursor:grab}
#pad[aria-disabled=true]{cursor:default;--accent:#8599ad}
#pad.held{border-color:var(--accent);cursor:grabbing}
#pad span{position:absolute;color:#b6cede;font-size:12px;font-weight:650;pointer-events:none}
#pad .up{top:5%}#pad .down{bottom:5%}#pad .west{left:5%}#pad .east{right:5%}
#stick{position:absolute;width:27%;aspect-ratio:1;border-radius:50%;background:radial-gradient(circle at 50% 36%,#21435b 10%,#0e2434 70%);border:3px solid var(--accent);box-shadow:0 6px 14px #0008,inset 0 0 0 5px #173447;pointer-events:none}
#pad.held #stick{background:var(--accent);box-shadow:0 0 20px #4ddacb44}
#pad span{z-index:1;text-shadow:0 1px 3px #00111d}
#pad.held span{color:#eafcff}
#pad.held #stick{background:radial-gradient(circle,#146b6a 0 40%,#55e1cd 42% 100%)}
#speed{appearance:none;width:100%;height:32px;margin:4px 0;background:linear-gradient(to right,var(--cyan) var(--fill),#31465a var(--fill)) center/100% 7px no-repeat;border:0;padding:0;touch-action:pan-y;cursor:pointer}
#speed::-webkit-slider-thumb{appearance:none;width:24px;height:24px;border:3px solid #eaffff;border-radius:50%;background:#0b837e}
#speed::-moz-range-thumb{width:20px;height:20px;border:3px solid #eaffff;border-radius:50%;background:#0b837e}
#neutral{width:100%;margin-top:10px;color:var(--cyan);border-color:#326866}
#driveCmd{overflow-wrap:anywhere}
#pad:focus-visible{outline:2px solid var(--amber)}
.modes .active{opacity:1}
.meter strong{font-size:23px;font-variant-numeric:tabular-nums}.meter label{font-size:11px}.meter>div:last-child{text-align:right}
#driveCmd{font-size:13px;line-height:1.4;min-height:36px;margin:10px 0 0}
.numbers{font-variant-numeric:tabular-nums}.numbers strong{font-variant-numeric:tabular-nums}
#driveHint{margin:0 0 8px;line-height:1.4;font-size:13px}
#driveDetails{margin-top:12px;padding-top:10px;border-top:1px solid #2b424f}
#driveDetails summary{padding:5px 0}#driveDetails .rows{margin-top:10px}
.guide{max-width:420px;margin:auto;color:var(--muted);font-size:13px;line-height:1.55}
.guide p{margin:8px 0}.split{font-size:12px;color:var(--muted)}#powerTag{color:var(--amber)}
@media(max-width:860px){
  .console{display:flex;flex-direction:column;gap:12px;align-items:stretch;max-width:470px;margin:auto}
  #helm h2{font-size:17px}.helmTop{margin-bottom:9px;padding-bottom:10px}
  .meter strong{font-size:20px}.meter{margin:0 2px}.guide{max-width:none;margin:0}
  .guide p{margin:4px 0}#driveCmd{min-height:21px;margin:3px 0 0}
  .speed{margin-bottom:0}#driveDetails{margin-top:8px;padding-top:6px}
}
@media(max-width:620px){.modes{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:5px}
  .modes button{grid-column:span 2;padding:7px 1px;letter-spacing:0;font-size:clamp(10px,2.8vw,12px)}
  .modes button:nth-child(n+4){grid-column:span 3}.sticky>div{min-width:0}
  #flags{font-size:10px}#state{white-space:normal;padding:6px 8px}
  #helm{padding:12px}.speed button{font-size:12px}#helm .badge{font-size:10px;padding:6px 8px}
}
</style></head><body><main><header><div><div class="eyebrow">MEKATRONİK / DENGE KONTROLÜ</div><h1>İki Tekerlekli Denge Robotu</h1><small>V2.7 · ESP32-S3 · MPU6050 · 1600 darbe/devir</small></div><span class="badge bad" id="conn">BAĞLANTI YOK</span></header>
<div class="notice"><b>V2.7 fiziksel olarak doğrulanmadı. BENCH yalnız havadaki tekerlekler içindir.</b> Destek düzeneği ve bağımsız güç kesme gerekir. DURDUR yalnız STEP darbelerini keser. Sürücüler enerjili kalabilir.</div>
<div class="sticky"><div><span class="badge" id="state">—</span> <small id="flags">—</small><div id="faultBanner" role="alert" class="bad" style="font-size:12px;overflow-wrap:anywhere"></div></div><button class="stop" id="stop" onclick="stopNow()">■ DURDUR</button></div>
<div class="grid">
<section class="card full">
<div class="controls modes"><button data-mode="DIAGNOSTIC">DIAGNOSTIC</button><button data-mode="BENCH">BENCH</button><button data-mode="BALANCE">BALANCE</button><button data-mode="DRIVE_DIAG">DRIVE_DIAG</button><button data-mode="DRIVE">DRIVE</button></div>
<p id="modeInfo">Karttan güncel durum bekleniyor.</p>
<div id="apiMsg" aria-live="polite"></div>
</section>
<section class="card full" id="helm" hidden>
<div class="helmTop"><h2>Sürüş kumandası</h2><span class="badge" id="powerTag"></span></div>
<div class="console">
  <div class="numbers">
    <div class="meter"><div><label>Sol komut · Hz</label><strong id="wheelL">—</strong></div><div><label>Pitch · °</label><strong class="good" id="pitch">—</strong></div><div><label>Sağ komut · Hz</label><strong id="wheelR">—</strong></div></div>
    <p id="driveCmd" class="good" role="status">Başlatma bekleniyor.</p>
    <div class="split"><label for="speed">İleri / geri · teorik hız</label><strong id="speedText">—</strong></div>
    <input id="speed" type="range" min="20" max="150" step="1" value="75" disabled>
    <div class="split"><span>İleri / geri <b id="driveSet">—</b></span><span>Dönüş <b id="turnSet">—</b></span></div>
  </div>
  <div id="pad" role="group" aria-label="Joystick · ok tuşlarıyla da kullanılabilir" tabindex="0" aria-disabled="true">
    <span class="up">İleri</span><span class="down">Geri</span><span class="west">Sol</span><span class="east">Sağ</span>
    <div id="stick"></div>
  </div>
  <div class="guide">
    <button id="neutral" disabled>Nötr</button>
    <p id="driveHint">Joystick’i sürükle. Merkeze dön veya bırak. Denge önceliğinden sonra yeniden dokun.</p>
    <p><b class="good">Bırakınca veya Nötr ile</b> sürüş isteği sıfırlanır. Denge için tekerler hareket edebilir.</p>
    <p><b class="bad">DURDUR</b> denge dahil tüm STEP çıkışlarını kapatır.</p>
    <p id="linkRule"></p>
    <p>Enkoder yok. Gösterilen Hz değerleri komuttur.</p>
  </div>
</div>
<details id="driveDetails"><summary>Sürüş telemetrisi</summary>
  <div class="rows numbers"><span>İstek · hız / dönüş (Hz)</span><span id="driveTargets">—</span>
    <span>Rampa · hız / dönüş (Hz)</span><span id="driveRamps">—</span>
    <span>Hız referansı · teorik (cm/s)</span><span id="nominalSpeed">—</span>
    <span>Dönüş komutu · teorik (°/s)</span><span id="nominalTurn">—</span>
    <span>Gyro · U ekseni (°/s)</span><span id="yawGyro">—</span>
    <span>Yol hatası (STEP)</span><span id="pathError">—</span>
    <span>Son sıra / komut yaşı</span><span id="driveHealth">—</span>
    <span>Denge önceliği</span><span id="priorityLimits">—</span>
    <span>Nötrde yeniden izin</span><span id="holdLimits">—</span>
    <span>Komut durumu</span><span id="drivePermit">—</span>
  </div>
  <p class="muted">Teorik dönüşte sol yön pozitiftir. Hesapta 100 mm yarıçap, 384,2 mm iz, dik gövde ve kaymasız adım takibi varsayılır. Gyro değeri, U eksenindeki ölçümden ofset çıkarılarak bulunur.</p>
</details>
</section>
<section class="card metric"><small>Dengeye göre pitch</small><strong id="angle">—</strong><small>° · öne eğim pozitif</small></section><section class="card metric"><small>Pitch açısal hız</small><strong id="rate">—</strong><small>°/s</small></section><section class="card metric"><small>Kontrol örneklemesi</small><strong id="hz">—</strong><small>Hz · ölçülen veri aralığı</small></section><section class="card metric"><small>Frekans komutu</small><strong id="vel">—</strong><small>pulse/s · ölçüm değil</small></section>
<section class="card wide"><h2>Açı yanıtı <small> / son 20 saniye</small></h2><canvas class="chart" id="anglePlot"></canvas><div class="legend"><span><i class="dot" style="background:#43d9d0"></i>Filtrelenmiş</span><span><i class="dot" style="background:#76a9fa"></i>İvme açısı</span><span><i class="dot" style="background:#ffcb73"></i>Referans</span></div></section>
<section class="card side"><h2>Devreye alma</h2>
<div id="message" class="statusline muted">Bekleniyor…</div>
<div class="rows"><span>Başlatma koşulu</span><span id="armReason">—</span><span>Son başlatma</span><span id="lastArm">—</span><span>Son hata</span><span id="lastFault">—</span><span>Kaynak / sayaç</span><span id="faultOrigin">—</span><span>IMU / panel yaşı (ms)</span><span id="ages">—</span></div>
<div class="bar"><div id="calbar"></div></div>
<div class="controls"><button id="calBtn" onclick="act('cal')">Gyro + denge sıfırı</button><button id="clearBtn" onclick="act('clear')">Kilidi kaldır</button></div>
<div id="physical" hidden>
<label><input type="checkbox" id="verifyCheck"> Öne eğim ve gyro işareti pozitif. İki teker pozitif komutta ileri yönde.</label>
<div class="controls"><button id="confirmBtn" onclick="verify()">Yönleri doğrula</button></div>
<label><input type="checkbox" id="armCheck"> <span id="supportText">Robot destekli, hareket alanı boş ve güç kesme hazır.</span></label>
<label id="limitsRow"><input type="checkbox" id="limitsCheck"> Seçili sınırları tekerler havadayken kontrol ettim. Düşme desteği hazır.</label>
</div>
<div class="controls"><button id="startBtn" class="primary" onclick="startRun()">Başlat</button></div>
<small>25 ms veri boşluğu STEP'i durdurur. Yeniden başlatma elle yapılır. 100 ms sensör kaybında kontrol kilitlenir. DRIVE dışındaki modlarda 3 s panel kaybı da kilidi tetikler. DRIVE'da 350 ms sonra sürüş isteği sıfırlanır. IMU verisi güncelse denge devam eder.</small>
</section>
<section class="card half"><h2 id="law">Kontrol kazançları</h2>
<div class="fields">
<label>Kp<input id="kp" type="number" min="0" max="2000" step="any" required></label><label>Ki<input id="ki" type="number" min="0" max="1000" step="any" required></label><label>Kd<input id="kd" type="number" min="0" max="500" step="any" required></label><label>Kv (kapalı)<input id="kv" type="number" min="0" max="5" step="any" required></label>
<label>I üst sınırı (Hz)<input id="iCap" type="number" min="0" max="300" step="any" required></label>
<label>D filtresi (ms)<input id="dMs" type="number" min="0" max="100" step="any" required></label>
<label>I geri beslemesi (kapalı)<input id="iAssist" type="number" min="0" max="2.5" step="any" required></label>
<label>P filtresi ×2 (ms)<input id="pMs" type="number" min="0" max="50" step="any" required></label>
<label>Maks. Hz<input id="maxF" type="number" min="100" max="1200" step="1" required></label>
<label>Maks. Hz/s<input id="maxA" type="number" min="100" max="4000" step="any" required></label>
<label>İnce ayar (°)<input id="ref" type="number" min="-5" max="5" step="any" required></label>
<label>Filtre τ (s)<input id="tau" type="number" min=".05" max="2" step="any" required></label>
</div>
<div class="controls"><button class="primary" id="configBtn" onclick="applyConfig()">Ayarları uygula</button><button id="defaultsBtn" onclick="profileCmd('defaults')">Simülasyon profilini yükle</button><button id="legacyBtn" hidden onclick="profileCmd('legacy')">V1.6 · 80 / 0 / 5</button><button id="syncBtn" onclick="syncInputs()">Karttan oku</button></div>
<div class="rows"><span id="gainNames">Etkin Kp / Ki / Kd / Kv</span><span id="activeGains">—</span><span>Etkin sınırlar</span><span id="activeLimits">—</span><span>P</span><span id="p">—</span><span>I</span><span id="i">—</span><span>D</span><span id="d">—</span><span>D için gyro (°/s)</span><span id="filteredRate">—</span><span id="auxLabel">Etkin I sınırı (Hz)</span><span id="effectiveI">—</span><span id="trackingLabel">Hedef − komut (Hz)</span><span id="tracking">—</span><span id="travelLabel">Net STEP / sınır</span><span id="travel">—</span><span>Ham toplam</span><span id="rawPID">—</span><span>İvme komutu (Hz/s)</span><span id="accel">—</span><span id="targetLabel">Hedef frekans (Hz)</span><span id="targetHz">—</span><span>Hız / ivme doygunluğu</span><span id="limits">—</span></div>
<div id="slotControls"><h2 style="margin-top:18px">Kayıtlı profiller</h2><label>Profil yuvası<select id="slot"><option value="1">Profil 1</option><option value="2">Profil 2</option><option value="3">Profil 3</option></select></label>
<div class="controls"><button id="saveBtn" onclick="profileCmd('save')">Etkin profili kaydet</button><button id="loadBtn" onclick="profileCmd('load')">Kayıttan yükle</button></div>
<small>Yalnız kaydet düğmesi PID, I sınırı, P/D filtreleri ve motor sınırlarını kalıcı belleğe yazar. BENCH yuvaları ayrıdır. BALANCE ve DIAGNOSTIC aynı profili kullanır. Açılışta DIAGNOSTIC seçilir. I katkısı en fazla hız tavanının %25’i olabilir. BALANCE ve DIAGNOSTIC yön değişiminde ters kalan I katkısını temizler. Doyumda birikim sınırlanır. Kv ve I geri beslemesi kapalıdır.</small></div><p class="muted" id="fixedNote" hidden>DRIVE ve DRIVE_DIAG sabit kazançlarla çalışır. Yalnız ince ayar, eksenler ve DIR değiştirilebilir.</p></section>
<div class="half">
<section class="card"><h2>Motor yön testi <small> / BENCH · 700 ms</small></h2><label><input type="checkbox" id="testCheck"> Tekerlekler havada, gövde sabit ve hareket alanı boş.</label><div class="motorrow"><span>Sol</span><button data-cmd="test" onclick="test(1,-1)">← Geri</button><button data-cmd="test" onclick="test(1,1)">İleri →</button></div><div class="motorrow"><span>Sağ</span><button data-cmd="test" onclick="test(2,-1)">← Geri</button><button data-cmd="test" onclick="test(2,1)">İleri →</button></div><div class="motorrow"><span>İkisi</span><button data-cmd="test" onclick="test(0,-1)">← Geri</button><button data-cmd="test" onclick="test(0,1)">İleri →</button></div><div class="rows"><span>Sol nominal frekans / rpm</span><span id="left">—</span><span>Sağ nominal frekans / rpm</span><span id="right">—</span><span>Üretilen adım sayacı S / Sa</span><span id="steps">—</span></div></section>
<section class="card" style="margin-top:12px"><h2>Yönler ve düşme eşiği</h2>
<div class="fields" style="grid-template-columns:1fr 1fr"><label>İleri F<select id="f"></select></label><label>Yukarı U<select id="u"></select></label>
<label>Sol DIR ters<select id="invL"><option value="0">Hayır</option><option value="1">Evet</option></select></label><label>Sağ DIR ters<select id="invR"><option value="0">Hayır</option><option value="1" selected>Evet</option></select></label>
<label>Kesme açısı (°)<input id="cut" type="number" min="3" max="15" step="any" required></label>
</div><div class="controls"><button id="cfg2" onclick="applyConfig()">Tüm ayarları uygula</button></div>
<small>BALANCE için düşme ve başlangıca göre 320 net darbe sınırı. BENCH’te bu iki koruma yoktur. Eksen değişimi yeniden kalibrasyon, DIR değişimi yön onayı gerektirir.</small></section></div>
<section class="card wide"><h2>Motor komutları ve jiroskop</h2>
<canvas class="chart" id="motorPlot" style="height:165px"></canvas>
<div class="legend"><span style="color:#43d9d0">Rampa çıkışı</span><span id="targetLegend" style="color:#d5a2ff">PID hedefi</span><span id="leftLegend" style="color:#76a9fa">Sol STEP</span><span id="rightLegend" style="color:#ffcb73">Sağ STEP</span></div>
<canvas class="chart" id="accelPlot" style="height:150px"></canvas><small>İvme komutu (Hz/s)</small>
<canvas class="chart" id="gyroPlot" style="height:145px"></canvas><small>Gyro (°/s) · turuncu ölçüm / turkuaz D filtresi</small>
<p class="muted">Enkoder yok. Frekanslar komut değerleridir. DIAGNOSTIC ve DRIVE_DIAG modlarında yalnız teorik komut değişir.</p></section>
<section class="card side"><h2>IMU ve tanılama</h2><div class="rows"><span>Ax / Ay / Az (g)</span><span id="accXYZ">—</span><span>Gx / Gy / Gz (°/s)</span><span id="gyroXYZ">—</span><span>Gyro bias (°/s)</span><span id="biasXYZ">—</span><span>İvme normu (g)</span><span id="norm">—</span><span>Kaydedilen denge açısı (°)</span><span id="zeroAngle">—</span><span>Mutlak filtre açısı (°)</span><span id="rawAngle">—</span><span>İvme açısı (sıfıra göre °)</span><span id="accAngle">—</span><span>İvme düzeltmesi</span><span id="accUsed">—</span><span>Sensör sıcaklığı (°C)</span><span id="temp">—</span><span>Son Δt (ms)</span><span id="dt">—</span><span>I²C hata / yeni veri yok</span><span id="errors">—</span><span>IMU bekleme / toparlanma</span><span id="imuRecovery">—</span><span>Kısa toparlanma / STEP kesmesi</span><span id="gapStats">—</span><span>En uzun örnek arası (ms)</span><span id="maxGap">—</span><span>Son I²C register / kod</span><span id="busInfo">—</span><span>INT sayacı</span><span id="ints">—</span><span>Denge kontrol adedi</span><span id="balanceCycles">—</span><span>Son denge denemesi tepe komutu (Hz)</span><span id="peakF">—</span><span>Son hata anı açı / gyro</span><span id="faultAtt">—</span><span>Son hata anı Δt / komut</span><span id="faultCmd">—</span></div><p class="muted">INT sayacı yalnızca tanılama içindir. 200 Hz IMU veri hazır biti daha kısa aralıkla sorgulanır. Tanılama <a href="/api/ping" style="color:var(--cyan)">Ping</a> · <a href="/api/status" style="color:var(--cyan)">JSON</a> (hareket durduktan sonra açın).</p></section>
<section class="card full"><h2>Hızlı deney kaydı · kart RAM’i</h2>
<div class="controls"><button class="primary" id="fastBtn" disabled onclick="downloadTrace()">Hızlı CSV indir</button><span id="fastCount" class="muted">—</span></div>
<div id="fastMsg" class="statusline" aria-live="polite"></div>
<small>Her denetim başlangıcında otomatik, yaklaşık 100 Hz. Durdurduktan sonra indir. Sonraki başlatma veya güç kesintisi bu kaydı siler. Bellek dolunca en eski satırlar yenilenir. Son satır duruş öncesi değerleri ve duruş nedenini taşır.</small>
<h2 style="margin-top:18px">Tam telemetri · tarayıcı</h2><div class="controls"><button onclick="toggleLog()" id="logBtn">● Kaydı başlat</button><button id="slowBtn" onclick="exportCSV()">CSV indir</button><button onclick="clearLog()">Kaydı temizle</button><span class="muted" id="logCount">0 örnek</span></div><small>Tarayıcı yaklaşık 150 ms aralıkla sorgular. Kaydı durdurmak motorları durdurmaz. CSV en fazla 18.000 satır tutar. accel (Hz/s) ivme, vel (Hz) frekans komutudur. Kayıtlar tarayıcı yenilenince silinir. Grafik kütüphanesi ve internet gerekmez.</small></section>
</div></main><script>
'use strict';const $=id=>document.getElementById(id),fmt=(x,d=2)=>x!=null&&Number.isFinite(+x)?(+x).toFixed(d):'—';const put=(id,v)=>$(id).textContent=v;let last=null,points=[],log=[],recording=false,online=false,initialized=false,lastOk=0,pollBusy=false;const axes=[[-3,'−Z'],[-2,'−Y'],[-1,'−X'],[1,'+X'],[2,'+Y'],[3,'+Z']];for(const id of ['f','u'])for(const [v,t] of axes){const o=document.createElement('option');o.value=v;o.textContent=t;$(id).append(o)}$('f').value=1;$('u').value=3;
const keys=['kp','ki','kd','kv','iCap','dMs','pMs','iAssist','maxF','maxA','tau','ref','cut','f','u','invL','invR'];
let downloading=false;
let busy=false,dirty=false,waiting=0,waitTime=0;
const modes=[...document.querySelectorAll('[data-mode]')];
const note=s=>put('apiMsg',s);
const driving=t=>t?.profile==='DRIVE'||t?.profile==='DRIVE_DIAG';
const diagnostic=t=>t?.profile==='DIAGNOSTIC'||t?.profile==='DRIVE_DIAG';
const setupKeys=['ref','f','u','invL','invR'];
const pad=$('pad'),slider=$('speed');
let held=null,driveN=0,scale=75,lastTelemetry=-Infinity,stopRev=null,driveNote='';
function inRun(t){
  return driving(t)&&t.state==='RUNNING'&&t.revision!==stopRev;
}
function canDrive(){
  return inRun(last)&&online&&!document.hidden&&performance.now()-lastTelemetry<340&&
    !last.driveBlocked&&!last.imuPaused&&!last.imuGrace&&last.imu&&last.timer&&last.cal&&
    (last.profile==='DRIVE_DIAG'?last.dry:!last.dry&&last.verified)&&
    last.driveLimit>0&&last.turnLimit>0&&driveN<16777214;
}
function levels(){
  return [Math.min(scale,last.driveLimit),Math.min(80,last.turnLimit)];
}
function driveButtons(){
  const ready=canDrive();
  pad.setAttribute('aria-disabled',String(!ready));
  $('neutral').disabled=!inRun(last);
  slider.disabled=!!held||!inRun(last)||!online;
  slider.value=scale;
  slider.style.setProperty('--fill',((scale-20)/160*100)+'%');
  if(!driving(last))return;
  const [v,w]=levels();
  put('speedText',fmt(v*2*Math.PI*10/1600)+' cm/s');
  put('driveSet',v+' Hz');put('turnSet',w+' Hz');
  const status=!online?'Telemetri kesildi':last.state==='FAULT'?'Hata kilidi':stopRev===last.revision?'Duruş teyidi bekleniyor':!inRun(last)?'Başlatma bekleniyor':
    last.driveBlocked?'Denge öncelikli · '+(last.quietSeconds>0?fmt(last.quietSeconds*100,0)+'%':'toparlanıyor'):!ready?'Güncel veri bekleniyor':
    held?held.name+' · basılı':driveNote||(last.driveFresh&&(last.driveRequest||last.turnRequest)?'Sürüş isteği etkin':'Nötr · joystick’i sürükle');
  if($('driveCmd').textContent!==status)put('driveCmd',status);
  $('driveCmd').className=ready&&!driveNote?'good':'warn';
}
// The browser never queues repeated presses. A newer zero supersedes an in-flight
// command by sequence number, even if their HTTP responses arrive out of order.
async function drivePost(v,w){
  const data={epoch:held?.epoch??last.driveEpoch,rev:last.revision,profile:last.profile,run:last.armAck,n:++driveN,ms:last.ms,v,w};
  const c=new AbortController(),timer=setTimeout(()=>c.abort(),230);
  try{
    const r=await fetch('/api/drive',{method:'POST',cache:'no-store',keepalive:!v&&!w,signal:c.signal,
      headers:{'X-Robot-Control':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(data)});
    if(!r.ok)throw Error('HTTP '+r.status);
    await r.json();
  }finally{clearTimeout(timer)}
}
function release(reason='',force=false,sendZero=true){
  const h=held;
  if(!h&&!force)return;
  held=null;driveNote=reason;
  if(h){
    keysDown.clear();$('stick').style.transform='';
    clearInterval(h.timer);h.el.classList.remove('held');
    if(h.pointer!=null&&h.el.hasPointerCapture(h.pointer))h.el.releasePointerCapture(h.pointer);
  }
  if(sendZero&&inRun(last)&&driveN<16777215){
    const n=driveN+1,rev=last.revision,run=last.armAck;
    drivePost(0,0).catch(()=>{
      if(!held&&last.revision===rev&&last.armAck===run&&driveN===n){
        driveNote='Nötr onayı yok · tuşu bırak';driveButtons();
      }
    });
  }
  driveButtons();
}
function repeat(h){
  if(held!==h)return;
  const now=performance.now();
  if(!canDrive()||h.epoch!==last.driveEpoch||now-h.sent>240||h.rev!==last.revision||h.run!==last.armAck||h.profile!==last.profile){
    release('Komut kesildi · yeniden bas');return;
  }
  if(h.pending)return;
  h.pending=true;h.sent=now;
  drivePost(h.v,h.w).catch(()=>{if(held===h)release('İstek kesildi · yeniden bas')})
    .finally(()=>{h.pending=false});
}
const keysDown=new Set();
function moveStick(x,y){
  const distance=Math.hypot(x,y);
  const r=Math.min(1,distance);
  const gain=r<=.12?0:(r-.12)/.88;
  const [v,w]=levels();
  const dx=distance?x/distance:0,dy=distance?y/distance:0;
  held.v=Math.round(v*gain*dy);
  held.w=Math.round(-w*gain*dx);
  held.name='İleri '+held.v+' Hz · Dönüş '+held.w+' Hz';
  const travel=pad.clientWidth*.32*r;
  $('stick').style.transform='translate('+dx*travel+'px,'+(-dy*travel)+'px)';
  if(!held.v&&!held.w)held.name='Merkez · nötr';
  driveButtons();
}
function beginStick(pointer){
  if(!canDrive()||held)return false;
  if(pointer!==null)pad.setPointerCapture(pointer);
  held={el:pad,pointer,rev:last.revision,run:last.armAck,profile:last.profile,epoch:last.driveEpoch,
        v:0,w:0,name:'Merkez',pending:false,sent:performance.now()};
  driveNote='';pad.classList.add('held');
  const current=held;
  current.timer=setInterval(()=>repeat(current),100);
  return true;
}
function pointerMove(e){
  if(held?.pointer!==e.pointerId)return;
  const box=pad.getBoundingClientRect(),radius=box.width*.35;
  const x=(e.clientX-box.left-box.width/2)/radius;
  const y=(box.top+box.height/2-e.clientY)/radius;
  if(!(e.buttons&1)||Math.hypot(x,y)>1.65){release();return}
  moveStick(x,y);
}
pad.onpointerdown=e=>{
  if(e.button!==0||!e.isPrimary||!beginStick(e.pointerId))return;
  e.preventDefault();pointerMove(e);
  if(held)repeat(held);
};
pad.onpointermove=pointerMove;
pad.onlostpointercapture=e=>{if(held?.pointer===e.pointerId)release()};
const arrows=['ArrowUp','ArrowDown','ArrowLeft','ArrowRight'];
function updateKeys(){
  moveStick(Number(keysDown.has('ArrowRight'))-Number(keysDown.has('ArrowLeft')),
            Number(keysDown.has('ArrowUp'))-Number(keysDown.has('ArrowDown')));
}
pad.onkeydown=e=>{
  if(!arrows.includes(e.key))return;
  e.preventDefault();
  if(e.repeat||held?.pointer!=null)return;
  if(!held&&!beginStick(null))return;
  keysDown.add(e.key);updateKeys();repeat(held);
};
pad.onkeyup=e=>{
  if(held?.pointer!==null||!keysDown.delete(e.key))return;
  if(keysDown.size)updateKeys();else release();
};
pad.onblur=()=>{if(held?.pointer===null)release()};
$('pad').oncontextmenu=e=>e.preventDefault();
$('neutral').onclick=()=>release('',true);
slider.oninput=()=>{if(!held)scale=+slider.value;driveButtons()};
window.addEventListener('pointerdown',e=>{if(held&&e.pointerId!==held.pointer)release()},true);
for(const event of ['pointerup','pointercancel'])window.addEventListener(event,e=>{if(held?.pointer===e.pointerId)release()},true);
for(const event of ['blur','pagehide'])window.addEventListener(event,()=>release('Komut kesildi · yeniden bas'));
window.addEventListener('keydown',e=>{if(e.key==='Escape')release()});
function renderDrive(t,prev,reset){
  const changed=reset||!prev||t.revision!==prev.revision||t.profile!==prev.profile||t.armAck!==prev.armAck;
  if(changed||!inRun(t)){
    release('',false,false);driveNote='';driveN=t.driveSeq||0;
    if(changed)scale=75;
  }
  $('helm').hidden=!driving(t);
  if(!driving(t))return;
  driveN=Math.max(driveN,t.driveSeq||0);
  if(held&&(!canDrive()||held.epoch!==t.driveEpoch))release('Komut kesildi · yeniden bas');
  put('powerTag',diagnostic(t)?'TANI · STEP KAPALI':t.state==='RUNNING'?'STEP ETKİN':'STEP KAPALI');
  put('driveHint',diagnostic(t)?'Kısa basışlarla dene. Sabit IMU ile uzun sürüş isteği yol hatası biriktirebilir.':
    'Joystick’i sürükle. Merkeze dön veya bırak. Denge önceliğinden sonra yeniden dokun.');
  put('linkRule',diagnostic(t)?'Komut 350 ms içinde yenilenmezse sürüş isteği sıfırlanır. Panel 3 s kesilirse tanılama kilitlenir.':
    'Komut 350 ms içinde yenilenmezse sürüş isteği sıfırlanır. Panel bağlantısı kesilse de IMU verisi güncelse denge sürer.');
  put('wheelL',fmt(t.cmdL,0));put('wheelR',fmt(t.cmdR,0));put('pitch',fmt(t.angle));
  $('pitch').className=Math.abs(t.angle)>=3?'warn':'good';
  put('driveTargets',fmt(t.driveRequest,0)+' / '+fmt(t.turnRequest,0));
  put('driveRamps',fmt(t.driveRef,1)+' / '+fmt(t.turnHz,1));
  const step=2*Math.PI*.100/1600,up='xyz'[Math.abs(t.u)-1],gyro=t['g'+up],bias=t['b'+up];
  put('nominalSpeed',fmt(t.driveRef*step*100));
  put('nominalTurn',fmt(t.turnHz*2*step/.3842*180/Math.PI));
  put('yawGyro',Number.isFinite(gyro)&&Number.isFinite(bias)?fmt((gyro-bias)*Math.sign(t.u)):'—');
  put('pathError',fmt(t.pathError,1));
  put('driveHealth',t.driveSeq+' / '+(t.driveSeq?fmt(t.driveAge,0)+' ms':'—'));
  put('priorityLimits','±'+fmt(t.priorityDeg,1)+'° / '+t.priorityRate+'°/s / '+t.prioritySteps+' STEP');
  put('holdLimits','1 s · ±'+fmt(t.holdDeg,1)+'° / '+t.holdSteps+' STEP');
  put('drivePermit',t.driveBlocked?'Denge öncelikli':t.driveFresh?'Güncel':'İstek yok');
  if(changed&&inRun(t)&&!document.hidden)$('helm').scrollIntoView({block:'start'});
}
for(const k of keys)$(k).oninput=()=>{dirty=true;buttons()};
for(const b of modes)b.onclick=()=>act('mode',{next:b.dataset.mode});
function uncheck(){for(const k of ['armCheck','verifyCheck','testCheck','limitsCheck'])$(k).checked=false}
function syncInputs(){
  if(!last)return;
  const bench=last.profile==='BENCH';
  $('ref').min=bench?-5:-1; $('ref').max=bench?5:1;
  $('ki').max=bench?100:1000;$('kd').max=bench?500:100;$('iCap').max=bench?2000:300;
  $('maxF').max=bench?8000:1200;$('maxA').max=bench?20000:4000;
  for(const k of keys)$(k).value=last[k]==null?'':Number((+last[k]).toPrecision(7));
  dirty=false;buttons()
}
function buttons(){
  const idle=online&&!downloading&&!busy&&!waiting&&['READY','IDLE'].includes(last?.state);
  const ready=idle&&last.imu&&last.cal&&last.timer&&last.state==='READY', bench=last?.profile==='BENCH';
  const drive=driving(last);driveButtons();
  for(const k of keys){
    $(k).disabled=!idle||k==='kv'||k==='iAssist'||(bench&&['dMs','pMs','iAssist','iCap'].includes(k))||(drive&&!setupKeys.includes(k));
    $(k).parentElement.hidden=drive&&!setupKeys.includes(k)&&!['cut','tau','maxA','maxF'].includes(k);
  }
  for(const b of modes){b.disabled=!idle||b.dataset.mode===last?.profile;b.classList.toggle('active',b.dataset.mode===last?.profile)}
  for(const id of ['configBtn','cfg2','syncBtn','defaultsBtn','legacyBtn','saveBtn','loadBtn','slot'])$(id).disabled=!idle;
  for(const id of ['saveBtn','loadBtn','slot','defaultsBtn'])$(id).disabled=!idle||drive||(id==='saveBtn'&&dirty);
  $('slotControls').hidden=$('defaultsBtn').hidden=drive;
  $('fixedNote').hidden=!drive;
  $('fastBtn').disabled=!online||busy||waiting||downloading||!last?.traceN||!['IDLE','READY','FAULT'].includes(last.state);
  $('clearBtn').disabled=!(online&&!busy&&!waiting&&last?.state==='FAULT');
  $('calBtn').disabled=!(idle&&last.imu);
  $('confirmBtn').disabled=!ready||dirty;
  for(const b of document.querySelectorAll('[data-cmd="test"]'))b.disabled=!ready||!bench||dirty;
  $('startBtn').disabled=!ready||dirty||!(diagnostic(last)||last.verified);
}
async function timedFetch(path,opts={}){const c=new AbortController();const timer=setTimeout(()=>c.abort(),1400);try{return await fetch(path,{...opts,signal:c.signal})}finally{clearTimeout(timer)}}
async function post(path,data={}){const res=await timedFetch(path,{method:'POST',headers:{'X-Robot-Control':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(data)});const j=await res.json();if(!res.ok)throw Error(j.error||res.status);return j}
async function send(path,args){
  if(busy||waiting||downloading||!online)return;
  busy=true;buttons();
  const rev=last.revision;
  try{
    const ans=await post(path,{...args,rev,profile:last.profile});
    if(ans.saved)note('Etkin kazançlar ve sınırlar kaydedildi.');
    else if(last.revision===rev){waiting=rev;waitTime=Date.now();note('Komut alındı. Kart yanıtı bekleniyor…')}
    else note(last.msg);
  }catch(e){note('İstek hatası · '+e.message)}
  finally{busy=false;buttons()}
}
function act(action,x={}){return send('/api/action',{action,...x})}
async function stopNow(){
  stopRev=last?.revision;release('',false,false);
  uncheck();waiting=0;note('Durdurma isteği gönderiliyor…');
  try{await post('/api/action',{action:'stop'});note('STEP kapatıldı.')}catch(e){note('Durdurma doğrulanamadı. Fiziksel güç kesmeyi kullanın.')}
}
function applyConfig(){
  const data={}; for(const k of driving(last)?setupKeys:keys){const el=$(k);if(el.value===''||!el.checkValidity()){el.reportValidity();return note('Geçersiz değer · '+k)}data[k]=el.value}
  if(Math.abs(+data.f)===Math.abs(+data.u))return note('F ve U farklı eksenler olmalı.');
  uncheck();send('/api/config',data)
}
function profileCmd(op){uncheck();send('/api/profile',{op,slot:$('slot').value})}
function verify(){if(!$('verifyCheck').checked)return note('Önce fiziksel yönleri doğrulayın.');act('confirm')}
function test(motor,sign){if(!$('testCheck').checked)return note('Tekerlerin havada olduğunu onaylayın.');act('test',{motor,sign,lifted:1})}
function startRun(){
  if(document.hidden||dirty||!online)return;
  const support=+$('armCheck').checked,limits=+$('limitsCheck').checked;
  if(!diagnostic(last)&&!support)return note('Mekanik destek onayı gerekli.');
  if(['BALANCE','DRIVE'].includes(last.profile)&&!limits)return note('Önce seçili sınırları kontrol edin.');
  if(last.profile==='DRIVE'&&!confirm('DRIVE · Denge etkinleşecek.\n'+last.maxF+' Hz · '+last.maxA+' Hz/s\nPanel kopsa da denge sürebilir.\nMekanik destek içinde başlatılsın mı?'))return;
  if(last.profile==='BALANCE'&&!confirm('BALANCE · hız PID\nKp / Ki / Kd = '+[last.kp,last.ki,last.kd].join(' / ')+'\n'+last.maxF+' Hz · '+last.maxA+' Hz/s\nYalnız mekanik destek içinde. Başlatılsın mı?'))return;
  uncheck();act('arm',{support,limits,lifted:last.profile==='BENCH'?support:0})
}
function render(t){
  const prev=last,reset=prev&&t.ms<prev.ms,changed=!prev||reset||prev.profile!==t.profile;
  last=t;lastOk=Date.now();online=true;lastTelemetry=performance.now();
  if(reset||t.revision!==stopRev)stopRev=null;
  renderDrive(t,prev,reset);
  if(reset){points=[];waiting=0;note('Kart yeniden başladı.');if(recording)toggleLog()}
  if(changed||t.state==='FAULT')uncheck();
  if(waiting&&waiting!==t.revision){waiting=0;note(t.msg)}
  if(waiting&&Date.now()-waitTime>2000){waiting=0;note('Durum değişmedi. '+t.msg)}
  if(changed||prev.revision!==t.revision){syncInputs();if(changed||t.cal&&!prev?.cal)points=[]}
  const bench=t.profile==='BENCH',diag=diagnostic(t),drive=driving(t);
  $('physical').hidden=diag;$('limitsRow').hidden=bench;
  put('conn','● BAĞLI');$('conn').className='badge good';
  put('state',t.profile+' · '+t.state);$('state').className='badge '+(t.state==='FAULT'?'bad':t.state==='RUNNING'?'warn':'good');
  put('flags','IMU '+(t.imu?'✓':'×')+' · CAL '+(t.cal?'✓':'×')+' · YÖN '+(t.verified?'✓':'×'));
  $('legacyBtn').hidden=!bench;
  put('supportText',bench?'İki tekerlek havada, gövde sabit ve hareket alanı boş.':'Mekanik destek düşmeyi ve ilerlemeyi sınırlıyor. Güç kesme hazır.');
  put('modeInfo',diag?'STEP kapalı · BALANCE hız PID hesabı. Başlangıç 200 / 80 / 20, I sınırı ±60 Hz. Etkin değerleri aşağıda kontrol edin.':bench?'Yalnız sehpa · V1.6 hız PID. 694 kaydındaki ayarlar 200 / 80 / 20. Zemin korumaları kapalı.':'Destekli hız PID · Başlangıç ±1°. Kesme ±'+t.cut+'° veya '+t.travelLimit+' net darbe. Darbe sayacı gerçek mesafeyi ölçmez.');
  if(drive)put('modeInfo',(diag?'Çıkışsız sürüş tanılaması · STEP kapalı. ':'Destekli sürüş · tekerler hareket edebilir. ')+
    'Yol takibi komut darbelerine dayanır. STEP kesme sınırları ±'+t.cut+'° ve '+t.travelLimit+' STEP takip hatası.');
  put('law',t.profile+(drive?' · ivme kontrolü (Hz/s)':' · hız PID (Hz)'));
  put('defaultsBtn',bench?'694 profilini yükle':'V2.2 başlangıç ayarlarını yükle');
  put('fastCount',Math.min(t.traceN,t.traceCap)+' / '+t.traceCap+' satır'+(t.traceN>t.traceCap?' · eski satırlar aşıldı':''));
  put('gainNames',drive?'Etkin Kp / Kd / Kv / Kx':'Etkin Kp / Ki / Kd / Kv');
  put('auxLabel',drive?'D filtresi (ms)':'Etkin I sınırı (Hz)');
  put('effectiveI',fmt(drive?t.driveDms:Math.min(t.iCap,t.maxF*.25)));
  put('trackingLabel',drive?'Geri besleme (Hz/s)':'Hedef − komut (Hz)');
  put('tracking',fmt(drive?t.feedback:t.targetHz-t.vel));
  put('targetLabel',drive?'Hız referansı (Hz)':'Hedef frekans (Hz)');
  put('travelLabel',drive?'Yol hatası / sınır (STEP)':'Net STEP / sınır');
  put('travel',t.profile==='BALANCE'||drive?fmt(t.travel,0)+' / '+t.travelLimit:'—');
  put('startBtn',diag?'Tanılamayı başlat · STEP kapalı':bench?'Sehpa testini başlat':drive?'Destekli sürüşü başlat':'Destekli dengeyi başlat');
  put('targetLegend',drive?'Hız referansı':'PID hedefi');
  put('leftLegend',drive?'Sol komut':'Sol STEP');put('rightLegend',drive?'Sağ komut':'Sağ STEP');
  put('message',t.msg);put('faultBanner',t.state==='FAULT'?t.lastFault:t.imuPaused?'IMU arası · STEP kapalı':t.imuGrace?'Kısa IMU arası':'');
  put('faultOrigin',t.faultFrom+' / #'+t.faultCount);put('ages',t.sampleAge+' / '+t.heartbeatAge);
  put('imuRecovery',(t.imuPaused?'Durdu':t.imuGrace?'Kısa ara':'Normal')+' / '+t.imuRecoveries);
  put('gapStats',t.shortRecoveries+' / '+t.imuPauseCount);put('maxGap',fmt(t.maxGapUs/1000));
  put('busInfo','0x'+Number(t.busReg).toString(16)+' / '+t.busCode);
  for(const k of ['armReason','lastArm','lastFault','balanceCycles','ints'])put(k,t[k]??'—');
  $('calbar').style.width=Math.min(100,t.calN/4)+'%';
  for(const k of ['angle','rate','hz','vel','p','i','d','filteredRate','accel','targetHz','norm','accAngle','temp','dt','zeroAngle','rawAngle','peakF'])put(k,fmt(t[k]));
  if(drive)put('targetHz',fmt(t.driveRef));
  put('activeGains',(drive?[t.driveKp,t.driveKd,t.driveKv,t.driveKx]:[t.kp,t.ki,t.kd,t.kv]).map(x=>fmt(x,2)).join(' / '));
  put('rawPID',[t.p,t.i,t.d,t.feedback].every(Number.isFinite)?fmt(t.p+t.i+t.d+t.feedback):'—');
  put('activeLimits',t.maxF+' Hz / '+t.maxA+' Hz/s');
  put('limits',(t.satF?'Sınırda':'Serbest')+' / '+(t.satA?'Sınırda':'Serbest'));
  $('limits').className=t.satF||t.satA?'warn':'';
  put('accUsed',t.accUsed?'Aktif':'Gyro ağırlıklı');
  for(const id of ['left','right'])put(id,t[id]+' / '+fmt(t[id]*60/1600,1));
  put('steps',t.cl+' / '+t.cr);
  for(const [id,fields] of [['accXYZ',['ax','ay','az']],['gyroXYZ',['gx','gy','gz']],['biasXYZ',['bx','by','bz']]])put(id,fields.map(k=>fmt(t[k],3)).join(' / '));
  put('errors',t.errors+' / '+t.missed);
  put('faultAtt',fmt(t.faultAngle)+'° / '+fmt(t.faultRate)+'°/s');
  put('faultCmd',fmt(t.faultDt)+' ms / '+fmt(t.faultF)+' Hz');
  buttons();
  if(!points.length||points[points.length-1].ms!==t.ms){
    points.push(t);while(points.length&&points[0].ms<t.ms-20000)points.shift();
    if(recording){log.push(t);put('logCount',log.length+' örnek');if(log.length>=18000){toggleLog();note('CSV sınırına ulaşıldı.')}}
  }
  drawAll()
}
async function poll(){
  if(pollBusy)return;pollBusy=true;
  try{
    const ok=last&&Date.now()-lastOk<1500&&!document.hidden;
    const r=await timedFetch('/api/status',{cache:'no-store',headers:ok?{'X-Robot-Control':'1'}:{}});
    if(!r.ok)throw Error('HTTP '+r.status);
    const t=await r.json();
    if(t.version!=='2.7'||!Number.isFinite(t.ms)||!t.profile||!t.state)throw Error('Telemetri biçimi');
    if(last&&t.ms===last.ms&&Date.now()-lastOk>1000)throw Error('Veri yenilenmiyor');
    if(!last||last.ms!==t.ms)render(t)
  }catch(e){
    release('Telemetri kesildi · yeniden bas');
    if(Date.now()-lastOk>1000){
      online=false;put('conn','● VERİ YOK');$('conn').className='badge bad';note('Telemetri · '+e.message);
      put('state','BAĞLANTI YOK');$('state').className='badge bad';put('flags','Güncel durum bilinmiyor');
      if(driving(last)){
        put('powerTag','VERİ YOK');
        for(const k of ['wheelL','wheelR','pitch','driveTargets','driveRamps','nominalSpeed','nominalTurn','yawGyro','pathError','driveHealth','drivePermit'])put(k,'—');
        if(!diagnostic(last))put('faultBanner','Denge devam ediyor olabilir.');
      }
      buttons()
    }
  }finally{pollBusy=false;setTimeout(poll,150)}
}
function draw(id,series,minRange,unit){const c=$(id),w=c.clientWidth,h=c.clientHeight;if(w<20||h<20)return;const d=Math.min(devicePixelRatio||1,2);if(c.width!==Math.round(w*d)||c.height!==Math.round(h*d)){c.width=Math.round(w*d);c.height=Math.round(h*d)}const x=c.getContext('2d');x.setTransform(d,0,0,d,0,0);x.clearRect(0,0,w,h);const L=52,R=w-12,T=14,B=h-25;let mx=minRange;for(const p of points)for(const [key] of series)if(Number.isFinite(p[key]))mx=Math.max(mx,Math.abs(p[key])*1.12);const scale=Math.pow(10,Math.floor(Math.log10(mx)));mx=Math.ceil(mx/scale*2)/2*scale;let end=points[points.length-1]?.ms||0;const px=ms=>L+(ms-(end-20000))/20000*(R-L),py=v=>T+(mx-v)/(2*mx)*(B-T);x.font='11px system-ui';x.textAlign='right';x.textBaseline='middle';for(let j=0;j<=4;j++){const v=mx*(1-j/2),yy=py(v);x.strokeStyle=j===2?'#567086':'#27384a';x.beginPath();x.moveTo(L,yy);x.lineTo(R,yy);x.stroke();x.fillStyle='#98aec1';x.fillText(fmt(v,mx<10?1:0),L-6,yy)}x.textAlign='center';for(let j=0;j<=4;j++){let xx=L+(R-L)*j/4;x.strokeStyle='#27384a';x.beginPath();x.moveTo(xx,T);x.lineTo(xx,B);x.stroke();x.fillStyle='#98aec1';x.fillText((-20+j*5)+'s',xx,B+14)}x.textAlign='left';x.fillText(unit,2,8);x.save();x.beginPath();x.rect(L,T,R-L,B-T);x.clip();for(const [key,color] of series){x.strokeStyle=color;x.lineWidth=1.8;x.beginPath();let prev=null;for(const p of points){let v=p[key];if(!Number.isFinite(v)){prev=null;continue}if(prev===null||p.ms-prev>500)x.moveTo(px(p.ms),py(v));else x.lineTo(px(p.ms),py(v));prev=p.ms}x.stroke()}x.restore()}
function drawAll(){
  draw('anglePlot',[['angle','#43d9d0'],['accAngle','#76a9fa'],['ref','#ffcb73']],5,'°');
  const drive=driving(last);
  draw('motorPlot',[[drive?'driveRef':'targetHz','#d5a2ff'],['vel','#43d9d0'],[drive?'cmdL':'left','#76a9fa'],[drive?'cmdR':'right','#ffcb73']],100,'Hz');
  draw('accelPlot',[['accel','#43d9d0']],250,'Hz/s');
  draw('gyroPlot',[['rate','#ffcb73'],['filteredRate','#43d9d0']],10,'°/s')
}
async function downloadTrace(){
  if(downloading||!last?.traceN)return;
  const id=last.traceId,n=Math.min(last.traceN,last.traceCap),parts=[];
  downloading=true;buttons();
  try{
    for(let offset=0;offset<n;offset+=16){
      put('fastMsg','Aktarılıyor · '+offset+' / '+n);
      const res=await timedFetch('/api/trace',{method:'POST',headers:{'X-Robot-Control':'1'},body:new URLSearchParams({id,offset})});
      if(!res.ok)throw Error('Kayıt değişti veya kart meşgul.');
      const chunk=await res.text();
      if(chunk.split('\n').length-1!==Math.min(16,n-offset)+(offset===0?1:0))throw Error('Eksik satır');
      parts.push(chunk);
    }
    const url=URL.createObjectURL(new Blob(parts,{type:'text/csv;charset=utf-8'}));
    const a=document.createElement('a');a.href=url;a.download='denge_v27_hiz_'+Date.now()+'.csv';
    document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),10000);
    put('fastMsg',n+' satır hazır. Tarayıcının indirmelerini kontrol et.');
  }catch(e){put('fastMsg',e.message+' Yeni deneme başlatmadan tekrar indir.')}
  finally{downloading=false;buttons()}
}
function toggleLog(){if(!recording&&log.length>=18000)return note('Önce kaydı indirin ve temizleyin.');recording=!recording;$('logBtn').textContent=recording?'■ Kaydı durdur':'● Kaydı başlat'}function clearLog(){if(confirm('Kayıt silinsin mi?')){log=[];put('logCount','0 örnek')}}function exportCSV(){if(!log.length){put('apiMsg','Kayıt yok.');return}let keys=Object.keys(log[0]);let csv=keys.join(',')+'\n'+log.map(t=>keys.map(k=>'"'+String(t[k]).replaceAll('"','""')+'"').join(',')).join('\n');let url=URL.createObjectURL(new Blob([csv],{type:'text/csv;charset=utf-8'}));let a=document.createElement('a');a.href=url;a.download='denge_v27_'+Date.now()+'.csv';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000)}window.addEventListener('resize',drawAll);
document.addEventListener('visibilitychange',()=>{
  if(!document.hidden||!last||!['RUNNING','MOTOR_TEST'].includes(last.state))return;
  if(driving(last))release('Komut kesildi · yeniden bas');
  else post('/api/action',{action:'stop'}).catch(()=>{});
});
buttons();poll();
</script></body></html>
)DASH";
