const colHeadersEl = document.getElementById("colHeaders");
const rowHeadersEl = document.getElementById("rowHeaders");
const boardGridEl = document.getElementById("boardGrid");
const playerScoreEl = document.getElementById("playerScore");
const computerScoreEl = document.getElementById("computerScore");
const statusMessageEl = document.getElementById("statusMessage");

function renderBoard(state) {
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

  // 3. 绘制 6x6 棋盘格子与黑白棋子
  boardGridEl.innerHTML = "";
  for (let r = 0; r < state.boardSize; r++) {
    for (let c = 0; c < state.boardSize; c++) {
      const cell = document.createElement("div");
      cell.className = "cell";
      cell.dataset.row = r;
      cell.dataset.col = c;
      cell.title = `${state.rowLabels[r]}${state.colLabels[c]}`;

      const piece = state.board[r][c];
      if (piece === "X" || piece === "O") {
        const disc = document.createElement("div");
        disc.className = piece === "X" ? "disc black" : "disc white";
        cell.appendChild(disc);
      }

      boardGridEl.appendChild(cell);
    }
  }

  // 4. 更新双方比分与状态提示
  playerScoreEl.textContent = state.playerCount;
  computerScoreEl.textContent = state.computerCount;
  statusMessageEl.textContent = state.message;
}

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
