// ============================================================
// CẤU HÌNH FIREBASE
// ============================================================
const firebaseConfig = {};

const authMailAndPass = {
  email: "esp32@gasalarm.com",
  password: "esp32pass123",
};

firebase.initializeApp(firebaseConfig);
const auth = firebase.auth();
const db = firebase.database();

// ─────────────────────────────────────────────────────────────
// Trạng thái nội bộ
// ─────────────────────────────────────────────────────────────
let alarmEnabled = true;
let isTestMode = false;

// Giá trị test hiện tại (gửi lên Firebase)
let testValues = { gas: 0, temperature: 25, presence: false };

// ─────────────────────────────────────────────────────────────
// Chart.js setup
// ─────────────────────────────────────────────────────────────
const MAX_POINTS = 30;

const chartDefaults = {
  responsive: true,
  maintainAspectRatio: false,
  animation: { duration: 300 },
  plugins: {
    legend: { display: false },
    tooltip: {
      backgroundColor: "#1e293b",
      borderColor: "#334155",
      borderWidth: 1,
      titleColor: "#94a3b8",
      bodyColor: "#f8fafc",
    },
  },
  scales: {
    x: {
      ticks: { color: "#64748b", maxTicksLimit: 6, maxRotation: 0 },
      grid: { color: "#1e293b" },
    },
    y: { ticks: { color: "#64748b" }, grid: { color: "#334155" } },
  },
};

function makeLabels() {
  return Array(MAX_POINTS).fill("");
}
function makeData() {
  return Array(MAX_POINTS).fill(null);
}

const chartGas = new Chart(document.getElementById("chart-gas").getContext("2d"), {
  type: "line",
  data: {
    labels: makeLabels(),
    datasets: [
      {
        data: makeData(),
        borderColor: "#f97316",
        backgroundColor: "rgba(249,115,22,0.1)",
        borderWidth: 2,
        pointRadius: 0,
        tension: 0.4,
        fill: true,
      },
    ],
  },
  options: {
    ...chartDefaults,
    scales: {
      ...chartDefaults.scales,
      y: {
        ...chartDefaults.scales.y,
        min: 0,
        max: 4095,
        ticks: { ...chartDefaults.scales.y.ticks, stepSize: 1000 },
      },
    },
  },
});

const chartTemp = new Chart(document.getElementById("chart-temp").getContext("2d"), {
  type: "line",
  data: {
    labels: makeLabels(),
    datasets: [
      {
        data: makeData(),
        borderColor: "#22d3ee",
        backgroundColor: "rgba(34,211,238,0.1)",
        borderWidth: 2,
        pointRadius: 0,
        tension: 0.4,
        fill: true,
      },
    ],
  },
  options: {
    ...chartDefaults,
    scales: {
      ...chartDefaults.scales,
      y: {
        ...chartDefaults.scales.y,
        min: 0,
        max: 120,
        ticks: { ...chartDefaults.scales.y.ticks, callback: (v) => v + "°C" },
      },
    },
  },
});

const chartPresence = new Chart(document.getElementById("chart-presence").getContext("2d"), {
  type: "bar",
  data: {
    labels: makeLabels(),
    datasets: [
      {
        data: makeData(),
        backgroundColor: (ctx) => (ctx.raw === 1 ? "rgba(34,197,94,0.7)" : "rgba(100,116,139,0.3)"),
        borderColor: (ctx) => (ctx.raw === 1 ? "#22c55e" : "#475569"),
        borderWidth: 1,
        borderRadius: 3,
      },
    ],
  },
  options: {
    ...chartDefaults,
    scales: {
      ...chartDefaults.scales,
      y: {
        ...chartDefaults.scales.y,
        min: 0,
        max: 1,
        ticks: {
          ...chartDefaults.scales.y.ticks,
          stepSize: 1,
          callback: (v) => (v === 1 ? "Có người" : "Không"),
        },
      },
    },
  },
});

function pushPoint(chart, value) {
  const now = new Date();
  const label = now.toLocaleTimeString("vi-VN", {
    hour: "2-digit",
    minute: "2-digit",
    second: "2-digit",
  });
  chart.data.datasets[0].data.push(value);
  chart.data.labels.push(label);
  if (chart.data.datasets[0].data.length > MAX_POINTS) {
    chart.data.datasets[0].data.shift();
    chart.data.labels.shift();
  }
  chart.update("none");
}

// ─────────────────────────────────────────────────────────────
// Đăng nhập Firebase
// ─────────────────────────────────────────────────────────────
auth
  .signInWithEmailAndPassword(authMailAndPass.email, authMailAndPass.password)
  .then(() => {
    setConnectionStatus(true);
    startListening();
  })
  .catch((err) => {
    console.error("Lỗi xác thực:", err);
    setConnectionStatus(false);
  });

// ─────────────────────────────────────────────────────────────
// Lắng nghe dữ liệu realtime
// ─────────────────────────────────────────────────────────────
function startListening() {
  db.ref("/device").on("value", (snapshot) => {
    const d = snapshot.val();
    if (!d) return;

    // Gas
    const gasVal = d.gas?.value ?? 0;
    const gasLeak = d.gas?.leak ?? false;
    document.getElementById("gas-value").textContent = gasVal;
    document.getElementById("gas-status").textContent = gasLeak ? "🔴 RÒ RỈ" : "🟢 Bình thường";
    document.getElementById("card-gas").className =
      "card" + (isTestMode ? " testing" : gasLeak ? " danger" : "");
    document.getElementById("badge-gas").textContent = gasVal;
    pushPoint(chartGas, gasVal);

    // Nhiệt độ
    const tempVal = d.temperature?.value ?? null;
    if (tempVal !== null && tempVal > -998) {
      const fireThr = parseFloat(document.getElementById("input-fire-thr").value) || 60;
      const highTemp = tempVal >= fireThr;
      document.getElementById("temp-value").textContent = tempVal.toFixed(1) + " °C";
      document.getElementById("temp-status").textContent = highTemp ? "⚠️ Cao" : "✅ Bình thường";
      document.getElementById("card-temp").className =
        "card" + (isTestMode ? " testing" : highTemp ? " warn" : "");
      document.getElementById("badge-temp").textContent = tempVal.toFixed(1) + "°C";
      pushPoint(chartTemp, tempVal);
    } else {
      document.getElementById("temp-value").textContent = "Lỗi cảm biến";
      document.getElementById("badge-temp").textContent = "—";
    }

    // Presence
    const presence = d.presence?.detected ?? false;
    document.getElementById("presence-value").textContent = presence
      ? "Có người"
      : "Không có người";
    document.getElementById("card-presence").className = "card" + (isTestMode ? " testing" : "");
    document.getElementById("badge-presence").textContent = presence ? "Có người" : "Không";
    pushPoint(chartPresence, presence ? 1 : 0);

    // Alarm
    updateAlarmBanner(d.alarm?.active ?? false, d.alarm?.source ?? "NONE");

    // Ngưỡng
    if (d.setting?.gasThreshold)
      document.getElementById("input-gas-thr").value = d.setting.gasThreshold;
    if (d.setting?.fireThreshold)
      document.getElementById("input-fire-thr").value = d.setting.fireThreshold;
    if (d.setting?.cooldownTime)
      document.getElementById("input-cooldown").value = d.setting.cooldownTime;

    // Toggle enable
    alarmEnabled = d.control?.enable ?? true;
    document.getElementById("btn-toggle").textContent = alarmEnabled
      ? "⏸ Tắt Báo Động"
      : "▶ Bật Báo Động";

    // Đồng bộ trạng thái test mode từ Firebase (phòng trường hợp nhiều tab)
    const fbTestMode = d.testMode?.active ?? false;
    if (fbTestMode !== isTestMode) applyTestModeUI(fbTestMode);
  });
}

// ─────────────────────────────────────────────────────────────
// TEST MODE
// ─────────────────────────────────────────────────────────────
function toggleTestMode() {
  isTestMode = !isTestMode;
  applyTestModeUI(isTestMode);

  if (isTestMode) {
    // Ghi trạng thái test mode và giá trị ban đầu lên Firebase
    db.ref("/device/testMode").set({
      active: true,
      gas: testValues.gas,
      temperature: testValues.temperature,
      presence: testValues.presence,
    });
  } else {
    db.ref("/device/testMode/active").set(false);
  }
}

function applyTestModeUI(active) {
  isTestMode = active;
  const banner = document.getElementById("test-banner");
  const btnTest = document.getElementById("btn-testmode");
  const ctrls = document.querySelectorAll(".test-control");

  if (active) {
    banner.classList.remove("hidden");
    btnTest.classList.add("active");
    btnTest.textContent = "✅ Thoát Test";
    ctrls.forEach((el) => el.classList.remove("hidden"));
    // Đồng bộ slider/input với giá trị hiện tại
    document.getElementById("slider-gas").value = testValues.gas;
    document.getElementById("input-gas").value = testValues.gas;
    document.getElementById("slider-temp").value = testValues.temperature;
    document.getElementById("input-temp").value = testValues.temperature;
    document.getElementById("toggle-presence").checked = testValues.presence;
  } else {
    banner.classList.add("hidden");
    btnTest.classList.remove("active");
    btnTest.textContent = "🧪 Chế độ Test";
    ctrls.forEach((el) => el.classList.add("hidden"));
    // Xóa viền vàng khỏi card
    ["card-gas", "card-temp", "card-presence"].forEach((id) => {
      const el = document.getElementById(id);
      el.classList.remove("testing");
    });
  }
}

// Handlers thanh trượt / input test
function onTestGas(val) {
  val = parseInt(val, 10);
  testValues.gas = val;
  document.getElementById("slider-gas").value = val;
  document.getElementById("input-gas").value = val;
  if (isTestMode) db.ref("/device/testMode/gas").set(val);
}

function onTestTemp(val) {
  val = parseFloat(val);
  testValues.temperature = val;
  document.getElementById("slider-temp").value = val;
  document.getElementById("input-temp").value = val;
  if (isTestMode) db.ref("/device/testMode/temperature").set(val);
}

function onTestPresence(checked) {
  testValues.presence = checked;
  if (isTestMode) db.ref("/device/testMode/presence").set(checked);
}

// ─────────────────────────────────────────────────────────────
// Alarm banner
// ─────────────────────────────────────────────────────────────
function updateAlarmBanner(active, source) {
  const banner = document.getElementById("alarm-banner");
  const icon = document.getElementById("alarm-icon");
  const text = document.getElementById("alarm-text");
  if (!active) {
    banner.className = "alarm-banner ok";
    icon.textContent = "✅";
    text.textContent = "Hệ thống bình thường";
  } else if (source === "GAS") {
    banner.className = "alarm-banner alarm-gas";
    icon.textContent = "💨";
    text.textContent = "⚠️ CẢNH BÁO: RÒ RỈ KHÍ GAS!";
  } else if (source === "FIRE") {
    banner.className = "alarm-banner alarm-fire";
    icon.textContent = "🔥";
    text.textContent = "🚨 CẢNH BÁO: PHÁT HIỆN CHÁY!";
  }
}

// ─────────────────────────────────────────────────────────────
// Điều khiển
// ─────────────────────────────────────────────────────────────
function resetAlarm() {
  db.ref("/device/control/reset")
    .set(true)
    .then(() => alert("Đã gửi lệnh Reset Cảnh Báo."))
    .catch((err) => console.error("Lỗi reset:", err));
}

function toggleAlarm() {
  alarmEnabled = !alarmEnabled;
  db.ref("/device/control/enable").set(alarmEnabled);
}

function updateThresholds() {
  const gasThr = parseInt(document.getElementById("input-gas-thr").value, 10);
  const fireThr = parseFloat(document.getElementById("input-fire-thr").value);
  const cooldown = parseInt(document.getElementById("input-cooldown").value, 10);
  if (isNaN(gasThr) || isNaN(fireThr) || isNaN(cooldown)) {
    alert("Giá trị ngưỡng không hợp lệ!");
    return;
  }
  db.ref("/device/setting")
    .update({ gasThreshold: gasThr, fireThreshold: fireThr, cooldownTime: cooldown })
    .then(() =>
      alert(`Đã lưu: Gas >= ${gasThr}, Nhiệt độ >= ${fireThr}C, Cooldown: ${cooldown} phút`),
    );
}

// ─────────────────────────────────────────────────────────────
// Kết nối
// ─────────────────────────────────────────────────────────────
function setConnectionStatus(online) {
  document.getElementById("conn-dot").className = "dot " + (online ? "online" : "offline");
  document.getElementById("conn-label").textContent = online ? "Đang kết nối" : "Mất kết nối";
}

db.ref(".info/connected").on("value", (snap) => setConnectionStatus(snap.val() === true));
