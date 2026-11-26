const colHeadersEl = document.getElementById("colHeaders");
const rowHeadersEl = document.getElementById("rowHeaders");
const boardGridEl = document.getElementById("boardGrid");
const playerScoreEl = document.getElementById("playerScore");
const computerScoreEl = document.getElementById("computerScore");
const statusMessageEl = document.getElementById("statusMessage");

const btnShowPlayer = document.getElementById("btnShowPlayer");
const btnShowComputer = document.getElementById("btnShowComputer");
const playerValidCountEl = document.getElementById("playerValidCount");
const computerValidCountEl = document.getElementById("computerValidCount");
const playerValidListEl = document.getElementById("playerValidList");
const computerValidListEl = document.getElementById("computerValidList");
const checkFormEl = document.getElementById("checkForm");
const coordInputEl = document.getElementById("coordInput");
const checkResultEl = document.getElementById("checkResult");

let currentState = null;
let inspectSide = "X"; // "X" = 玩家黑棋, "O" = 计算机白棋
let lastCheckedCell = null; // { row, col, valid }

function renderChips(container, moves, side) {
  container.innerHTML = "";
  if (!moves || moves.length === 0) {
    container.textContent = "无";
    return;
  }
  moves.forEach((m) => {
    const chip = document.createElement("button");
    chip.type = "button";
    chip.className = side === "X" ? "chip player" : "chip computer";
    chip.textContent = m.coord;
    chip.title = `点击用 C++ 检测 ${m.coord}`;
    chip.addEventListener("click", () => {
      inspectSide = side;
      updateSideButtons();
      coordInputEl.value = m.coord;
      checkCoordinate(m.coord, side);
    });
    container.appendChild(chip);
  });
}

function updateSideButtons() {
  btnShowPlayer.classList.toggle("active", inspectSide === "X");
  btnShowComputer.classList.toggle("active", inspectSide === "O");
}

function renderBoard(state) {
  currentState = state;

  // 1. 绘制顶部列首数字：1 ~ 6
  colHeadersEl.innerHTML = "";
  state.colLabels.forEach((colNum) => {
    const label = document.createElement("div");
    label.className = "col-label";
    label.textContent = colNum;
    colHeadersEl.appendChild(label);
  });

  // 2. 绘制左侧行首字母：A ~ F
  rowHeadersEl.innerHTML = "";
  state.rowLabels.forEach((rowChar) => {
    const label = document.createElement("div");
    label.className = "row-label";
    label.textContent = rowChar;
    rowHeadersEl.appendChild(label);
  });

  // 收集当前正在查看一方的有效走法集合，方便 O(1) 判断高亮
  const activeMoves = inspectSide === "X" ? state.playerValidMoves : state.computerValidMoves;
  const validSet = new Set(activeMoves.map((m) => `${m.row},${m.col}`));

  // 3. 绘制 6x6 棋盘格子、棋子与有效走法高亮提示
  boardGridEl.innerHTML = "";
  for (let r = 0; r < state.boardSize; r++) {
    for (let c = 0; c < state.boardSize; c++) {
      const coord = `${state.rowLabels[r]}${state.colLabels[c]}`;
      const cell = document.createElement("div");
      cell.className = "cell";
      cell.dataset.row = r;
      cell.dataset.col = c;
      cell.title = `点击检测坐标 ${coord}`;

      if (lastCheckedCell && lastCheckedCell.row === r && lastCheckedCell.col === c) {
        cell.classList.add(lastCheckedCell.valid ? "checked-valid" : "checked-invalid");
      }

      const piece = state.board[r][c];
      if (piece === "X" || piece === "O") {
        const disc = document.createElement("div");
        disc.className = piece === "X" ? "disc black" : "disc white";
        cell.appendChild(disc);
      } else if (validSet.has(`${r},${c}`)) {
        const hint = document.createElement("div");
        hint.className = inspectSide === "X" ? "valid-hint for-player" : "valid-hint for-computer";
        cell.appendChild(hint);
      }

      cell.addEventListener("click", () => {
        coordInputEl.value = coord;
        checkCoordinate(coord, inspectSide);
      });

      boardGridEl.appendChild(cell);
    }
  }

  // 4. 更新双方比分、有效走法清单与状态栏
  playerScoreEl.textContent = state.playerCount;
  computerScoreEl.textContent = state.computerCount;
  playerValidCountEl.textContent = state.playerValidCount;
  computerValidCountEl.textContent = state.computerValidCount;
  renderChips(playerValidListEl, state.playerValidMoves, "X");
  renderChips(computerValidListEl, state.computerValidMoves, "O");
  statusMessageEl.textContent = state.message;
}

async function checkCoordinate(coord, side) {
  try {
    const url = `/api/check?coord=${encodeURIComponent(coord)}&side=${encodeURIComponent(side)}`;
    const res = await fetch(url);
    const data = await res.json();

    checkResultEl.textContent = data.reason;
    checkResultEl.className = `check-result ${data.valid ? "valid" : "invalid"}`;

    if (data.row >= 0 && data.col >= 0) {
      lastCheckedCell = { row: data.row, col: data.col, valid: data.valid };
    } else {
      lastCheckedCell = null;
    }

    if (currentState) {
      renderBoard(currentState);
    }
  } catch (err) {
    checkResultEl.textContent = "检测失败：无法连接到 C++ 后端。";
    checkResultEl.className = "check-result invalid";
  }
}

btnShowPlayer.addEventListener("click", () => {
  inspectSide = "X";
  lastCheckedCell = null;
  updateSideButtons();
  if (currentState) renderBoard(currentState);
});

btnShowComputer.addEventListener("click", () => {
  inspectSide = "O";
  lastCheckedCell = null;
  updateSideButtons();
  if (currentState) renderBoard(currentState);
});

checkFormEl.addEventListener("submit", (e) => {
  e.preventDefault();
  checkCoordinate(coordInputEl.value, inspectSide);
});

async function loadState() {
  try {
    const res = await fetch("/api/state");
    if (!res.ok) {
      throw new Error("后端返回异常状态");
    }
    const state = await res.json();
    renderBoard(state);
  } catch (err) {
    statusMessageEl.textContent = "无法连接到 C++ 后端，请先运行 othello.exe 再打开本页面。";
  }
}

loadState();
