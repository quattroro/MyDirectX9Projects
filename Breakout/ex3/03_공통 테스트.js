/*
 * 03_공통 테스트.js — S0·S2·S3·S4 결과물 공통 테스트 (S1은 window.game이 없어서 해당 없음)
 *
 * 사용법
 *   1. 결과물 index.html을 크롬에서 연다.
 *   2. F12 → Console 탭에 이 파일 내용 전체를 붙여넣고 Enter.
 *   3. 표로 나온 PASS/FAIL과 마지막 줄의 합계를 01_결과 기록표.txt에 적는다.
 *
 * 원칙
 *   - 원본 스펙에서 해석 여지가 없는 규칙만 검사한다. (특수 벽돌 수 n, 버프 효과처럼 스펙이 정하지 않은 부분은 제외)
 *   - 특수 벽돌은 API로 종류를 지정할 수 없어서(setBricks에 종류 필드 없음) 02_기능 체크리스트로 확인한다.
 *   - 구현 차이를 견디도록 공은 벽돌 중앙을 수직으로 맞히고, 시간 판정에는 약간의 여유를 둔다.
 *   - 파괴된 벽돌은 bricks 배열에서 빠지거나 alive=false 둘 다 인정한다.
 *   - 테스트는 서로 독립이다. 하나가 예외로 멈춰도 나머지는 계속 실행된다.
 */
(() => {
  const G = window.game;
  if (!G) { console.error('[공통 테스트] window.game 이 없습니다.'); return; }

  const results = [];
  const press = k => { G.input(k, true); G.input(k, false); };
  const hold = (k, sec) => { G.input(k, true); G.step(sec); G.input(k, false); };
  const st = () => G.getState();
  const near = (a, b, e) => typeof a === 'number' && isFinite(a) && Math.abs(a - b) <= e;
  const brick = (s, c, r) => (s.bricks || []).find(b => b.col === c && b.row === r);
  const gone = b => !b || !b.alive;
  const spd = b => Math.hypot(b.vx, b.vy);
  const fmt = v => (typeof v === 'number' ? Math.round(v * 1000) / 1000 : JSON.stringify(v));

  function start(seed) { G.reset(seed == null ? 12345 : seed); press('Enter'); }
  function T(id, name, fn) {
    let ok = false, memo = '';
    try {
      const r = fn();
      ok = r === true;
      if (!ok) memo = typeof r === 'string' ? r : '조건 불충족';
    } catch (e) { memo = '예외: ' + (e && e.message ? e.message : e); }
    results.push({ id, 항목: name, 결과: ok ? 'PASS' : 'FAIL', 메모: memo });
  }

  // 공 경로 밖에 두는 클리어 방지용 벽돌, 벽돌과 떨어진 곳에 멈춰 있는 공
  const KEEP = { col: 7, row: 0, hp: 1, gold: false };
  const PARK = { x: 400, y: 350, vx: 0, vy: 0 };
  // (col, row) 벽돌 중앙을 아래에서 수직으로 맞히는 공
  const shootUp = (col, row, gap) => ({ x: 2 + col * 60 + 28, y: 60 + row * 24 + 20 + (gap || 30), vx: 0, vy: -300 });

  G.setAutoRun(false);

  /* ---------- API ---------- */
  T(1, 'API 함수가 모두 있음', () => {
    const top = ['reset', 'step', 'input', 'setAutoRun', 'getState'];
    const dbg = ['setBalls', 'setBricks', 'setLives', 'setPaddleX', 'setState'];
    const miss = top.filter(k => typeof G[k] !== 'function')
      .concat(dbg.filter(k => !G.debug || typeof G.debug[k] !== 'function').map(k => 'debug.' + k));
    return miss.length === 0 || '없음: ' + miss.join(', ');
  });

  /* ---------- 상태 전이 / 초기값 ---------- */
  T(2, 'reset 후 title', () => { G.reset(1); return st().state === 'title' || 'state=' + st().state; });
  T(3, 'title에서 Enter → playing', () => { G.reset(1); press('Enter'); return st().state === 'playing' || 'state=' + st().state; });
  T(4, 'title에서 Space → playing', () => { G.reset(1); press('Space'); return st().state === 'playing' || 'state=' + st().state; });
  T(5, '패들 규격 (y=600, 80x12)', () => {
    start(); const p = st().paddle;
    return (p.y === 600 && p.w === 80 && p.h === 12) || 'paddle=' + JSON.stringify(p);
  });
  T(6, '시작 시 공 1개가 패들 중앙 위에 붙어 대기 (r=6)', () => {
    start(); const s = st(), b = s.balls[0], p = s.paddle;
    if (s.balls.length !== 1) return '공 개수=' + s.balls.length;
    if (!b.attached) return 'attached=false';
    if (b.r !== 6) return 'r=' + b.r;
    return (near(b.x, p.x + p.w / 2, 1) && near(b.y, p.y - 6, 1.5)) || `공=(${fmt(b.x)},${fmt(b.y)}) 패들x=${fmt(p.x)}`;
  });
  T(7, 'step(1) → elapsed 1초', () => { start(); G.step(1); return near(st().elapsed, 1, 0.01) || 'elapsed=' + fmt(st().elapsed); });

  /* ---------- 패들 ---------- */
  T(8, '패들 이동 속도 420px/s', () => {
    start(); G.debug.setPaddleX(100); hold('Right', 0.5);
    return near(st().paddle.x, 310, 1.5) || 'x=' + fmt(st().paddle.x) + ' (기대 310)';
  });
  T(9, '패들이 화면 밖으로 나가지 않음', () => {
    start(); G.debug.setPaddleX(300); hold('Right', 2);
    const r = st().paddle.x; hold('Left', 3); const l = st().paddle.x;
    return (near(r, 400, 0.5) && near(l, 0, 0.5)) || `오른쪽 끝 x=${fmt(r)}(기대 400), 왼쪽 끝 x=${fmt(l)}(기대 0)`;
  });
  T(10, '대기 중인 공이 패들을 따라감', () => {
    start(); hold('Left', 0.3); const s = st();
    return near(s.balls[0].x, s.paddle.x + s.paddle.w / 2, 1) || `공x=${fmt(s.balls[0].x)} 패들중앙=${fmt(s.paddle.x + 40)}`;
  });
  T(11, 'Space → 수직 위로 300px/s 발사', () => {
    start(); press('Space'); const b = st().balls[0];
    return (!b.attached && near(b.vx, 0, 0.5) && near(b.vy, -300, 1)) || `attached=${b.attached} v=(${fmt(b.vx)},${fmt(b.vy)})`;
  });
  T(12, 'P 일시정지 동안 시간·공 정지, 다시 P로 재개', () => {
    start(); press('Space'); G.step(0.2); press('P');
    if (st().state !== 'paused') return 'P 후 state=' + st().state;
    const a = st(); G.step(1); const b = st();
    if (!near(a.elapsed, b.elapsed, 1e-9) || !near(a.balls[0].y, b.balls[0].y, 1e-9)) return '일시정지 중 진행됨';
    press('P'); return st().state === 'playing' || '재개 후 state=' + st().state;
  });

  /* ---------- 벽돌 / 점수 / 콤보 ---------- */
  T(13, '벽돌 좌표 공식 x=2+col*60, y=60+row*24, 56x20', () => {
    start(); G.debug.setBricks([{ col: 3, row: 2, hp: 1, gold: false }, { col: 7, row: 5, hp: 1, gold: false }]);
    const s = st(), a = brick(s, 3, 2), b = brick(s, 7, 5);
    if (!a || !b) return '벽돌 없음';
    return (a.x === 182 && a.y === 108 && a.w === 56 && a.h === 20 && b.x === 422 && b.y === 180)
      || `(3,2)=(${a.x},${a.y},${a.w}x${a.h}) (7,5)=(${b.x},${b.y})`;
  });
  T(14, '체력 1 벽돌 파괴 + 행별 점수 (row0=60 … row5=10)', () => {
    const bad = [];
    for (let r = 0; r < 6; r++) {
      start(); G.debug.setBricks([{ col: 0, row: r, hp: 1, gold: false }, KEEP]);
      G.debug.setBalls([shootUp(0, r)]); G.step(0.3);
      const s = st();
      if (!gone(brick(s, 0, r)) || s.score !== (6 - r) * 10) bad.push(`row${r}: 파괴=${gone(brick(s, 0, r))} 점수=${s.score}`);
    }
    return bad.length === 0 || bad.join(' / ');
  });
  T(15, '체력 2 벽돌: 1 감소, 점수·콤보 변화 없음', () => {
    start(); G.debug.setBricks([{ col: 0, row: 5, hp: 2, gold: true }, KEEP]);
    G.debug.setBalls([shootUp(0, 5)]); G.step(0.3);
    const s = st(), b = brick(s, 0, 5);
    return (b && b.alive && b.hp === 1 && s.score === 0 && s.combo === 0) || `hp=${b && b.hp} alive=${b && b.alive} score=${s.score} combo=${s.combo}`;
  });
  T(16, '콤보 배율 min(combo,5) — 60점 벽돌 7개 연속 = 1500점', () => {
    start();
    const list = []; for (let c = 0; c < 7; c++) list.push({ col: c, row: 0, hp: 1, gold: false });
    list.push({ col: 7, row: 5, hp: 1, gold: false });
    G.debug.setBricks(list);
    for (let c = 0; c < 7; c++) { G.debug.setBalls([shootUp(c, 0)]); G.step(0.3); }
    const s = st();
    return (s.score === 1500 && s.combo === 7) || `score=${s.score}(기대 1500) combo=${s.combo}(기대 7)`;
  });
  T(17, '패들 반사각 t×60°, 같은 속력 (t=0.5 → 30°)', () => {
    start(); G.debug.setBricks([KEEP]); G.debug.setPaddleX(200);
    G.debug.setBalls([{ x: 260, y: 580, vx: 0, vy: 300 }]); G.step(0.1);
    const b = st().balls[0];
    const ang = Math.atan2(b.vx, -b.vy) * 180 / Math.PI;
    return (b.vy < 0 && near(ang, 30, 0.5) && near(spd(b), 300, 1)) || `각도=${fmt(ang)}° 속력=${fmt(spd(b))} vy=${fmt(b.vy)}`;
  });
  T(18, '패들에 맞으면 combo = 0', () => {
    start(); G.debug.setBricks([{ col: 0, row: 5, hp: 1, gold: false }, KEEP]);
    G.debug.setBalls([shootUp(0, 5)]); G.step(0.3);
    if (st().combo !== 1) return '파괴 후 combo=' + st().combo;
    G.debug.setPaddleX(200); G.debug.setBalls([{ x: 240, y: 560, vx: 0, vy: 300 }]); G.step(0.2);
    return st().combo === 0 || '패들 반사 후 combo=' + st().combo;
  });
  T(19, '10개 파괴마다 속력 ×1.05, 모든 공에 즉시 적용', () => {
    start();
    const list = []; for (let c = 0; c < 8; c++) list.push({ col: c, row: 5, hp: 1, gold: false });
    list.push({ col: 0, row: 4, hp: 1, gold: false }, { col: 1, row: 4, hp: 1, gold: false }, KEEP);
    G.debug.setBricks(list);
    const order = []; for (let c = 0; c < 8; c++) order.push([c, 5]); order.push([0, 4], [1, 4]);
    let at9 = null;
    order.forEach(([c, r], i) => { G.debug.setBalls([shootUp(c, r, 40)]); G.step(0.4); if (i === 8) at9 = st().ballSpeed; });
    const s = st(), moving = s.balls.filter(b => !b.attached);
    const destroyed = list.slice(0, 10).filter(o => gone(brick(s, o.col, o.row))).length;
    if (destroyed !== 10) return '파괴된 벽돌 ' + destroyed + '/10';
    if (!near(at9, 300, 0.01)) return '9개 파괴 시 ballSpeed=' + fmt(at9) + ' (기대 300)';
    if (!near(s.ballSpeed, 315, 0.01)) return '10개 파괴 후 ballSpeed=' + fmt(s.ballSpeed) + ' (기대 315)';
    return (moving.length > 0 && moving.every(b => near(spd(b), 315, 0.5))) || '공 속력=' + moving.map(b => fmt(spd(b))).join(',');
  });

  /* ---------- 하강 ---------- */
  T(20, '10초마다 벽돌 24px 하강', () => {
    start(); G.debug.setBricks([{ col: 0, row: 0, hp: 1, gold: false }]); G.debug.setBalls([PARK]);
    G.step(9.9); const y1 = brick(st(), 0, 0).y;
    G.step(0.2); const y2 = brick(st(), 0, 0).y;
    return (y1 === 60 && y2 === 84) || `9.9초 y=${y1}(기대 60), 10.1초 y=${y2}(기대 84)`;
  });
  T(21, '공이 붙어 대기 중이면 하강 타이머 정지', () => {
    start(); G.debug.setBricks([{ col: 0, row: 0, hp: 1, gold: false }]); G.step(15);
    const s = st();
    return (s.balls[0].attached && brick(s, 0, 0).y === 60) || `attached=${s.balls[0].attached} y=${brick(s, 0, 0).y}`;
  });
  T(22, '벽돌 아래 모서리가 y=600에 닿으면 gameover', () => {
    start(); G.debug.setBricks([{ col: 0, row: 5, hp: 1, gold: false }]); G.debug.setBalls([PARK]);
    G.step(161);   // 16번 하강: 아래 모서리 584
    if (st().state !== 'playing') return '16번 하강 후 state=' + st().state + ' (기대 playing)';
    G.step(10);    // 17번째: 608
    return st().state === 'gameover' || '17번 하강 후 state=' + st().state;
  });

  /* ---------- 공 / 라이프 ---------- */
  T(23, '좌우 벽과 천장(y=0)에서 반사', () => {
    start(); G.debug.setBricks([{ col: 0, row: 5, hp: 1, gold: false }]);
    G.debug.setBalls([{ x: 470, y: 100, vx: 0, vy: -300 }]);
    let minY = Infinity; for (let i = 0; i < 60; i++) { G.step(1 / 120); minY = Math.min(minY, st().balls[0].y); }
    const top = st().balls[0];
    G.debug.setBalls([{ x: 20, y: 400, vx: -300, vy: 0 }]);
    let minX = Infinity; for (let i = 0; i < 30; i++) { G.step(1 / 120); minX = Math.min(minX, st().balls[0].x); }
    const side = st().balls[0];
    return (top.vy > 0 && minY >= 5 && minY <= 8 && side.vx > 0 && minX >= 5) || `천장 최저y=${fmt(minY)} vy=${fmt(top.vy)} / 벽 최소x=${fmt(minX)} vx=${fmt(side.vx)}`;
  });
  T(24, '공이 하나라도 남아 있으면 라이프 유지', () => {
    start(); G.debug.setBricks([KEEP]);
    G.debug.setBalls([{ x: 100, y: 630, vx: 0, vy: 300 }, PARK]); G.step(0.2);
    const s = st();
    return (s.lives === 3 && s.balls.length === 1) || `lives=${s.lives} 공 개수=${s.balls.length}`;
  });
  T(25, '공이 모두 사라지면 라이프 -1, 새 공 대기', () => {
    start(); G.debug.setBricks([KEEP]);
    G.debug.setBalls([{ x: 100, y: 630, vx: 0, vy: 300 }]); G.step(0.2);
    const s = st();
    return (s.lives === 2 && s.balls.length === 1 && s.balls[0].attached) || `lives=${s.lives} 공=${JSON.stringify(s.balls.map(b => b.attached))}`;
  });
  T(26, '라이프 0 → gameover', () => {
    start(); G.debug.setBricks([KEEP]); G.debug.setLives(1);
    G.debug.setBalls([{ x: 100, y: 630, vx: 0, vy: 300 }]); G.step(0.2);
    return st().state === 'gameover' || 'state=' + st().state + ' lives=' + st().lives;
  });
  T(27, '모든 벽돌 파괴 → clear', () => {
    start(); G.debug.setBricks([{ col: 0, row: 5, hp: 1, gold: false }]);
    G.debug.setBalls([shootUp(0, 5)]); G.step(0.3);
    return st().state === 'clear' || 'state=' + st().state;
  });

  /* ---------- 재시작 / 최고 점수 / 시드 ---------- */
  T(28, 'gameover → Enter → title → 새 게임은 모두 초기화', () => {
    start(); G.debug.setBricks([{ col: 0, row: 5, hp: 1, gold: false }, KEEP]);
    G.debug.setBalls([shootUp(0, 5)]); G.step(0.3);
    G.debug.setLives(1); G.debug.setBalls([{ x: 100, y: 630, vx: 0, vy: 300 }]); G.step(0.2);
    if (st().state !== 'gameover') return '게임오버가 안 됨: ' + st().state;
    press('Enter'); if (st().state !== 'title') return 'Enter 후 state=' + st().state;
    press('Enter'); const s = st();
    const bad = [];
    if (s.state !== 'playing') bad.push('state=' + s.state);
    if (s.score !== 0) bad.push('score=' + s.score);
    if (s.lives !== 3) bad.push('lives=' + s.lives);
    if (s.combo !== 0) bad.push('combo=' + s.combo);
    if (!near(s.ballSpeed, 300, 0.01)) bad.push('ballSpeed=' + s.ballSpeed);
    if (!near(s.elapsed, 0, 0.01)) bad.push('elapsed=' + s.elapsed);
    if (!s.bricks.length || !s.bricks.every(b => b.alive && b.y === 60 + b.row * 24)) bad.push('벽돌 초기화 안 됨');
    if (!(s.balls.length === 1 && s.balls[0].attached)) bad.push('대기 공 아님');
    return bad.length === 0 || bad.join(', ');
  });
  T(29, `최고 점수를 localStorage 'breakout_highscore'에 저장`, () => {
    start(); G.debug.setBricks([{ col: 0, row: 0, hp: 1, gold: false }, KEEP]);
    G.debug.setBalls([shootUp(0, 0)]); G.step(0.3);
    const s = st(), saved = parseInt(localStorage.getItem('breakout_highscore'), 10);
    return (s.highScore >= 60 && saved >= 60) || `highScore=${s.highScore} 저장값=${localStorage.getItem('breakout_highscore')}`;
  });
  T(30, '같은 시드 → 같은 벽돌 배치', () => {
    G.reset(777); const a = JSON.stringify(st().bricks);
    G.reset(777); const b = JSON.stringify(st().bricks);
    return a === b || '배치가 다름';
  });

  /* ---------- 정리 / 출력 ---------- */
  try { G.reset(1); G.setAutoRun(true); } catch (e) { /* ignore */ }
  const pass = results.filter(r => r.결과 === 'PASS').length;
  console.table(results);
  console.log(`[공통 테스트] ${pass} / ${results.length} PASS` +
    (pass < results.length ? '  실패 id: ' + results.filter(r => r.결과 !== 'PASS').map(r => r.id).join(', ') : ''));
  return `${pass} / ${results.length} PASS`;
})();
