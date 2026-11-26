const colHeadersEl = document.getElementById("colHeaders");
const rowHeadersEl = document.getElementById("rowHeaders");
const boardGridEl = document.getElementById("boardGrid");
const playerScoreEl = document.getElementById("playerScore");
const computerScoreEl = document.getElementById("computerScore");
const playerCardEl = document.getElementById("playerCard");
const computerCardEl = document.getElementById("computerCard");
const turnTextEl = document.getElementById("turnText");
const statusMessageEl = document.getElementById("statusMessage");

const currentValidCountEl = document.getElementById("currentValidCount");
const currentValidListEl = document.getElementById("currentValidList");
const moveFormEl = document.getElementById("moveForm");
const coordInputEl = document.getElementById("coordInput");
const moveFeedbackEl = document.getElementById("moveFeedback");
const historyListEl = document.getElementById("historyList");
const btnReset = document.getElementById("btnReset");

let currentState = null;
let invalidFlashCell = null;
let moveHistory = [];

function renderHistory() {
  historyListEl.innerHTML = "";
  if (moveHistory.length === 0) {
    const empty = document.createElement("li");
    empty.className = "history-empty";
    empty.textContent = "尚未落子，先点一个金色光圈试试吧！";
    historyListEl.appendChild(empty);
    return;
  }

  // 最新的步数显示在最前面
  for (let i = moveHistory.length - 1; i >= 0; i--) {
    const entry = moveHistory[i];
    const li = document.createElement("li");
    li.className = "history-item";

    const dot = document.createElement("span");
    dot.className = entry.side === "X" ? "mini-disc black" : "mini-disc white";
    dot.style.width = "14px";
    dot.style.height = "14px";

    const text = document.createElement("span");
    text.textContent = `第 ${i + 1} 步：${entry.side === "X" ? "黑棋" : "白棋"} → ${entry.coord}，翻转 ${entry.flippedCount} 子（${entry.flippedText}）`;

    li.appendChild(dot);
    li.appendChild(text);
    historyListEl.appendChild(li);
  }
}

function renderChips(moves, turnSide) {
  currentValidListEl.innerHTML = "";
  if (!moves || moves.length === 0) {
    currentValidListEl.textContent = "无有效走法";
    return;
  }

  moves.forEach((m) => {
    const chip = document.createElement("button");
    chip.type = "button";
    chip.className = turnSide === "X" ? "chip player" : "chip computer";
    chip.textContent = m.coord;
    chip.title = `点击立即落子在 ${m.coord}`;
    chip.addEventListener("click", () => submitMove(m.coord));
    currentValidListEl.appendChild(chip);
  });
}

function renderBoard(state) {
  currentState = state;

  // 1. 顶部列首数字 1 ~ 6
  colHeadersEl.innerHTML = "";
  state.colLabels.forEach((colNum) => {
    const label = document.createElement("div");
    label.className = "col-label";
    label.textContent = colNum;
    colHeadersEl.appendChild(label);
  });

  // 2. 左侧行首字母 A ~ F
  rowHeadersEl.innerHTML = "";
  state.rowLabels.forEach((rowChar) => {
    const label = document.createElement("div");
    label.className = "row-label";
    label.textContent = rowChar;
    rowHeadersEl.appendChild(label);
  });

  const activeMoves = state.currentTurn === "X" ? state.playerValidMoves : state.computerValidMoves;
  const validSet = new Set(activeMoves.map((m) => `${m.row},${m.col}`));
  const flippedSet = new Set((state.lastFlipped || []).map((f) => `${f.row},${f.col}`));

  // 3. 6x6 棋盘网格、棋子、落子/翻转动画与合法提示
  boardGridEl.innerHTML = "";
  for (let r = 0; r < state.boardSize; r++) {
    for (let c = 0; c < state.boardSize; c++) {
      const coord = `${state.rowLabels[r]}${state.colLabels[c]}`;
      const cell = document.createElement("div");
      cell.className = "cell";
      cell.dataset.row = r;
      cell.dataset.col = c;
      cell.title = `点击在 ${coord} 落子`;

      if (invalidFlashCell && invalidFlashCell.row === r && invalidFlashCell.col === c) {
        cell.classList.add("invalid-flash");
      }

      const piece = state.board[r][c];
      if (piece === "X" || piece === "O") {
        const disc = document.createElement("div");
        disc.className = piece === "X" ? "disc black" : "disc white";
        if (state.lastMove && state.lastMove.row === r && state.lastMove.col === c) {
          disc.classList.add("just-placed");
        } else if (flippedSet.has(`${r},${c}`)) {
          disc.classList.add("just-flipped");
        }
        cell.appendChild(disc);
      } else if (!state.gameOver && validSet.has(`${r},${c}`)) {
        const hint = document.createElement("div");
        hint.className = state.currentTurn === "X" ? "valid-hint for-player" : "valid-hint for-computer";
        cell.appendChild(hint);
      }

      cell.addEventListener("click", () => submitMove(coord));
      boardGridEl.appendChild(cell);
    }
  }

  // 4. 更新比分卡片、当前回合提示与可选走法
  playerScoreEl.textContent = state.playerCount;
  computerScoreEl.textContent = state.computerCount;

  playerCardEl.classList.toggle("active-turn", !state.gameOver && state.currentTurn === "X");
  computerCardEl.classList.toggle("active-turn", !state.gameOver && state.currentTurn === "O");
  turnTextEl.textContent = state.gameOver
    ? "对局已结束"
    : state.currentTurn === "X"
      ? "黑棋（玩家）"
      : "白棋（测试方）";

  currentValidCountEl.textContent = activeMoves.length;
  renderChips(activeMoves, state.currentTurn);
  statusMessageEl.textContent = state.message;
}

async function submitMove(coord) {
  try {
    const res = await fetch(`/api/move?coord=${encodeURIComponent(coord)}`);
    const data = await res.json();

    if (data.ok) {
      invalidFlashCell = null;
      coordInputEl.value = "";
      moveFeedbackEl.textContent = data.reason;
      moveFeedbackEl.className = "check-result valid";

      moveHistory.push({
        side: data.playedSide,
        coord: data.coord,
        flippedCount: data.flippedCount,
        flippedText: data.flippedText,
      });
      renderHistory();
      renderBoard(data.state);
    } else {
      moveFeedbackEl.textContent = data.reason;
      moveFeedbackEl.className = "check-result invalid";
      if (typeof data.row === "number" && data.row >= 0 && data.col >= 0) {
        invalidFlashCell = { row: data.row, col: data.col };
      } else {
        invalidFlashCell = null;
      }
      if (data.state) {
        renderBoard(data.state);
      }
    }
  } catch (err) {
    moveFeedbackEl.textContent = "落子请求失败：无法连接到 C++ 后端。";
    moveFeedbackEl.className = "check-result invalid";
  }
}

async function resetGame() {
  try {
    const res = await fetch("/api/reset");
    const state = await res.json();
    invalidFlashCell = null;
    moveHistory = [];
    coordInputEl.value = "";
    moveFeedbackEl.textContent = "棋盘已重置，点击任意发光合法位置即可落子！";
    moveFeedbackEl.className = "check-result neutral";
    renderHistory();
    renderBoard(state);
  } catch (err) {
    statusMessageEl.textContent = "重置失败：无法连接到 C++ 后端。";
  }
}

moveFormEl.addEventListener("submit", (e) => {
  e.preventDefault();
  submitMove(coordInputEl.value);
});

btnReset.addEventListener("click", resetGame);

async function loadState() {
  try {
    const res = await fetch("/api/state");
    if (!res.ok) throw new Error("后端异常");
    const state = await res.json();
    renderHistory();
    renderBoard(state);
  } catch (err) {
    statusMessageEl.textContent = "无法连接到 C++ 后端，请先运行 othello.exe 再打开本页面。";
  }
}

loadState();
