/* Proje gorsellestirmesinin tarayici motoru: ogrenci aglari (kapi agi, 8/4 bit tamsayi MLP) ve uc gorevin fizigi.
 * Aglar repodaki referansla ayni kurallar: gen/ref.py (kapi agi), gen/gen_klasik_c.py forward_int (tamsayi MLP).
 * gen/check_proje_motor.js bu dosyayi Node'da yukleyip Python'un eylemleriyle karsilastirir.
 * Fizik: CartPole sw/hil_fizik.h (gymnasium 1.x), Acrobot gymnasium 1.4 (book), Pendubot sw/pb_demo_fizik.h. */
(function (kok) {
  "use strict";
  var fr = Math.fround;

  /* ---------- kapi agi: termometre -> kapi katmanlari -> grup toplamlari ---------- */
  function kapiIleri(ag, x) {
    var D = ag.D, K = ag.K, bits = new Uint8Array(D * K);
    for (var d = 0; d < D; d++) {
      var v = fr(x[d]);
      for (var j = 0; j < K; j++) bits[d * K + j] = v > ag.T[d * K + j] ? 1 : 0;
    }
    var akt = [bits], h = bits;
    for (var l = 0; l < ag.katman.length; l++) {
      var G = ag.katman[l], o = new Uint8Array(G.length);
      for (var i = 0; i < G.length; i++) {
        var g = G[i];
        o[i] = (g[0] >> (3 - (2 * h[g[1]] + h[g[2]]))) & 1;
      }
      akt.push(o);
      h = o;
    }
    var puan = new Array(ag.eylem).fill(0);
    for (var k = 0; k < ag.eylem; k++) for (var m = 0; m < ag.grup; m++) puan[k] += h[k * ag.grup + m];
    return { eylem: argmax(puan), puan: puan, akt: akt };
  }

  /* ---------- tamsayi MLP (ap_fixed ile birebir: AP_RND, AP_SAT, tam birikec) ---------- */
  function nicemle(ag, x) {
    var q = new Array(x.length);
    for (var i = 0; i < x.length; i++) {
      var xn = fr(fr(fr(x[i]) - ag.mu[i]) / ag.sd[i]);
      var t = fr(fr(xn * 32) + 0.5);
      q[i] = Math.min(ag.hi, Math.max(ag.lo, Math.floor(t)));
    }
    return q;
  }

  function klasikIleri(ag, x) {
    var h = nicemle(ag, x), akt = [h.slice()];
    for (var l = 0; l < ag.katman.length; l++) {
      var L = ag.katman[l], o = new Array(L.W.length);
      var ca = Math.pow(2, L.sh_acc), cb = Math.pow(2, L.sh_b);
      for (var r = 0; r < L.W.length; r++) {
        var w = L.W[r], s = 0;
        for (var c = 0; c < w.length; c++) s += h[c] * w[c];
        var acc = s * ca + L.B[r] * cb;
        if (L.relu) {
          if (acc < 0) acc = 0;
          acc = L.s > 0 ? Math.floor((acc + Math.pow(2, L.s - 1)) / Math.pow(2, L.s)) : acc * Math.pow(2, -L.s);
          if (acc > L.amax) acc = L.amax;
        }
        o[r] = acc;
      }
      akt.push(o);
      h = o;
    }
    return { eylem: argmax(h), puan: h, akt: akt };
  }

  function argmax(a) {
    var b = 0;
    for (var i = 1; i < a.length; i++) if (a[i] > a[b]) b = i;
    return b;
  }

  function ileri(ag, x) { return ag.tur === "kapi" ? kapiIleri(ag, x) : klasikIleri(ag, x); }

  /* ---------- CartPole-v1 (euler, 50 Hz) ---------- */
  var CP = { g: 9.8, mc: 1.0, mp: 0.1, uzun: 0.5, f: 10.0, tau: 0.02, xmax: 2.4, thmax: 12 * 2 * Math.PI / 360 };
  function cpAdim(s, a, itme) {
    var tm = CP.mp + CP.mc, pml = CP.mp * CP.uzun;
    var f = (a === 1 ? CP.f : -CP.f) + (itme || 0);
    var c = Math.cos(s[2]), sn = Math.sin(s[2]);
    var temp = (f + pml * (s[3] * s[3]) * sn) / tm;
    var thacc = (CP.g * sn - c * temp) / (CP.uzun * (4.0 / 3.0 - CP.mp * (c * c) / tm));
    var xacc = temp - pml * thacc * c / tm;
    var n = [s[0] + CP.tau * s[1], s[1] + CP.tau * xacc, s[2] + CP.tau * s[3], s[3] + CP.tau * thacc];
    return { s: n, bitti: n[0] < -CP.xmax || n[0] > CP.xmax || n[2] < -CP.thmax || n[2] > CP.thmax };
  }
  function cpGozlem(s) { return [fr(s[0]), fr(s[1]), fr(s[2]), fr(s[3])]; }

  /* ---------- Acrobot-v1 (book, RK4, dt 0.2, 5 Hz) ---------- */
  var AC = { dt: 0.2, v1: 4 * Math.PI, v2: 9 * Math.PI, tork: [-1.0, 0.0, 1.0] };
  function acTurev(s, a) {
    var m1 = 1, m2 = 1, l1 = 1, lc1 = 0.5, lc2 = 0.5, I1 = 1, I2 = 1, g = 9.8, pi = Math.PI;
    var t1 = s[0], t2 = s[1], d1t = s[2], d2t = s[3];
    var d1 = m1 * Math.pow(lc1, 2) + m2 * (Math.pow(l1, 2) + Math.pow(lc2, 2) + 2 * l1 * lc2 * Math.cos(t2)) + I1 + I2;
    var d2 = m2 * (Math.pow(lc2, 2) + l1 * lc2 * Math.cos(t2)) + I2;
    var phi2 = m2 * lc2 * g * Math.cos(t1 + t2 - pi / 2.0);
    var phi1 = -m2 * l1 * lc2 * Math.pow(d2t, 2) * Math.sin(t2) - 2 * m2 * l1 * lc2 * d2t * d1t * Math.sin(t2) +
      (m1 * lc1 + m2 * l1) * g * Math.cos(t1 - pi / 2) + phi2;
    var dd2 = (a + d2 / d1 * phi1 - m2 * l1 * lc2 * Math.pow(d1t, 2) * Math.sin(t2) - phi2) /
      (m2 * Math.pow(lc2, 2) + I2 - Math.pow(d2, 2) / d1);
    var dd1 = -(d2 * dd2 + phi1) / d1;
    return [d1t, d2t, dd1, dd2];
  }
  function sar(x, m, M) { var d = M - m; while (x > M) x = x - d; while (x < m) x = x + d; return x; }
  function acAdim(s, a, itme) {
    var u = AC.tork[a] + (itme || 0), dt = AC.dt, dt2 = dt / 2.0, i;
    var k1 = acTurev(s, u), y = [];
    for (i = 0; i < 4; i++) y[i] = s[i] + dt2 * k1[i];
    var k2 = acTurev(y, u);
    for (i = 0; i < 4; i++) y[i] = s[i] + dt2 * k2[i];
    var k3 = acTurev(y, u);
    for (i = 0; i < 4; i++) y[i] = s[i] + dt * k3[i];
    var k4 = acTurev(y, u), n = [];
    for (i = 0; i < 4; i++) n[i] = s[i] + dt / 6.0 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]);
    n[0] = sar(n[0], -Math.PI, Math.PI);
    n[1] = sar(n[1], -Math.PI, Math.PI);
    n[2] = Math.min(AC.v1, Math.max(-AC.v1, n[2]));
    n[3] = Math.min(AC.v2, Math.max(-AC.v2, n[3]));
    return { s: n, bitti: -Math.cos(n[0]) - Math.cos(n[1] + n[0]) > 1.0 };
  }
  function acGozlem(s) {
    return [fr(Math.cos(s[0])), fr(Math.sin(s[0])), fr(Math.cos(s[1])), fr(Math.sin(s[1])), fr(s[2]), fr(s[3])];
  }

  /* ---------- Pendubot (yarisma benzetimi: dt 0.002, RK4, 6 Nm, 9 duzey) ---------- */
  var PB = { dt: 0.002, tmax: 6.0 };
  function pbTurev(p, x, tau0) {
    var q2 = x[1], v1 = x[2], v2 = x[3];
    var m1 = p.m1, m2 = p.m2, l1 = p.l1, r1 = p.r1, r2 = p.r2, I1 = p.I1, I2 = p.I2;
    var b1 = p.b1, b2 = p.b2, cf1 = p.cf1, cf2 = p.cf2, g = p.g, Ir = p.Ir, gr = p.gr;
    var c2 = Math.cos(q2), s2 = Math.sin(q2);
    var m00 = I1 + I2 + m2 * (l1 * l1) + 2.0 * m2 * l1 * r2 * c2 + (gr * gr) * Ir + Ir;
    var m01 = I2 + m2 * l1 * r2 * c2 - gr * Ir;
    var m11 = I2 + (gr * gr) * Ir;
    var C00 = -2.0 * m2 * l1 * r2 * s2 * v2, C01 = -m2 * l1 * r2 * s2 * v2, C10 = m2 * l1 * r2 * s2 * v1;
    var s1 = Math.sin(x[0]), s12 = Math.sin(x[0] + q2);
    var G0 = -m1 * g * r1 * s1 - m2 * g * (l1 * s1 + r2 * s12), G1 = -m2 * g * r2 * s12;
    var F0 = b1 * v1 + cf1 * Math.atan(100.0 * v1), F1 = b2 * v2 + cf2 * Math.atan(100.0 * v2);
    var f0 = G0 + tau0 - (C00 * v1 + C01 * v2) - F0, f1 = G1 - (C10 * v1) - F1;
    var r0 = 1.0 / m00, l = m01 * r0, ri = 1.0 / (m11 - l * m01);
    var i11 = ri, i10 = (-l) * ri, i01 = (0.0 - m01 * i11) * r0, i00 = (1.0 - m01 * i10) * r0;
    return [v1, v2, i00 * f0 + i01 * f1, i10 * f0 + i11 * f1];
  }
  function pbAdim(p, x, u) {
    var dt = PB.dt, i, t = [];
    var k1 = pbTurev(p, x, u);
    for (i = 0; i < 4; i++) t[i] = x[i] + 0.5 * dt * k1[i];
    var k2 = pbTurev(p, t, u);
    for (i = 0; i < 4; i++) t[i] = x[i] + 0.5 * dt * k2[i];
    var k3 = pbTurev(p, t, u);
    for (i = 0; i < 4; i++) t[i] = x[i] + dt * k3[i];
    var k4 = pbTurev(p, t, u), n = [];
    for (i = 0; i < 4; i++) n[i] = x[i] + dt * ((k1[i] + 2.0 * (k2[i] + k3[i]) + k4[i]) / 6.0);
    return n;
  }
  function pbGozlem(x) {
    return [fr(Math.cos(x[0])), fr(Math.sin(x[0])), fr(Math.cos(x[1])), fr(Math.sin(x[1])), fr(x[2]), fr(x[3])];
  }
  function pyMod(a, b) { var m = a % b; if (m !== 0 && (b < 0) !== (m < 0)) m += b; return m; }
  function pbBasari(x) {
    var y0 = pyMod(x[0], 2 * Math.PI), y1 = pyMod(x[1] + Math.PI, 2 * Math.PI) - Math.PI;
    return Math.abs(y0 - Math.PI) < 0.35 && Math.abs(y1) < 0.35 && Math.abs(x[2]) < 1.0 && Math.abs(x[3]) < 1.0;
  }
  /* Pendubot denetim dongusu: k = 5 (100 Hz) ya da 1 (500 Hz); gec = olcum gecikmesi (adim, 0.002 s). */
  function PbDongu(ag, p, k, gec) {
    this.ag = ag; this.p = p; this.k = k; this.gec = gec || 0;
    this.x = [0, 0, 0, 0]; this.gecmis = [this.x.slice()]; this.i = 0; this.u = 0; this.son = null;
  }
  PbDongu.prototype.adim = function (itme) {
    if (this.i % this.k === 0) {
      var xo = this.gecmis[Math.max(0, this.gecmis.length - 1 - this.gec)];
      this.son = ileri(this.ag, pbGozlem(xo));
      this.u = PB.tmax * (this.son.eylem - 4) / 4.0;
    }
    this.x = pbAdim(this.p, this.x, this.u + (itme || 0));
    this.gecmis.push(this.x.slice());
    if (this.gecmis.length > 64) this.gecmis.shift();
    this.i++;
    return this.x;
  };

  kok.Motor = {
    ileri: ileri, kapiIleri: kapiIleri, klasikIleri: klasikIleri, nicemle: nicemle,
    cpAdim: cpAdim, cpGozlem: cpGozlem, CP: CP, acAdim: acAdim, acGozlem: acGozlem, AC: AC,
    pbAdim: pbAdim, pbGozlem: pbGozlem, pbBasari: pbBasari, PbDongu: PbDongu, PB: PB
  };
})(typeof window !== "undefined" ? window : globalThis);
