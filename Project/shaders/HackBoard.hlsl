// ハッキング盤面のピクセルシェーダー
// 背景パネル・マス・経路ライン・カーソル・残り時間ゲージをまとめて描く
// HackBoardRenderer がレンダーターゲット全体に四角形を1枚描くときに使う

// DxLibの2D用頂点シェーダーの出力と並びを合わせる(先頭のSV_POSITIONを省くとUVがずれて0になる)
struct PS_INPUT
{
    float4 pos  : SV_POSITION;
    float4 dif  : COLOR0;
    float4 spc  : COLOR1;
    float2 uv   : TEXCOORD0;
    float2 uv1  : TEXCOORD1;
};

// C++側の HackBoardRenderer::BoardCB と並びを合わせること
cbuffer BoardCB : register(b4)
{
    float4 g_param0;    // xy:レンダーターゲットのサイズ(px)  zw:盤面の左上(px)
    float4 g_param1;    // xy:盤面のマス数  z:1マスのサイズ(px)  w:時間(秒)
    float4 g_param2;    // xy:カーソルのマス  z:経路のマス数  w:残り時間の割合
    float4 g_param3;    // xy:ゲージの左上(px)  zw:ゲージのサイズ(px)
    float4 g_param4;    // x:最後に動いた時刻  y:赤マスを踏んだ時刻  z:ゴールした時刻  w:踏んだ赤マスの番号
    float4 g_cells[64]; // x:マスの種類  y:光り始めた時刻(-1で未通過)  z:特殊ノードの種類  w:未使用
    float4 g_path[64];  // xy:経路のマス座標(順番どおり)
};

#define RT_SIZE      (g_param0.xy)
#define BOARD_ORIGIN (g_param0.zw)
#define BOARD_CELLS  (g_param1.xy)
#define CELL_PX      (g_param1.z)
#define TIME         (g_param1.w)
#define CURSOR       (g_param2.xy)
#define PATH_COUNT   (g_param2.z)
#define TIME_RATE    (g_param2.w)
#define GAUGE_ORIGIN (g_param3.xy)
#define GAUGE_SIZE   (g_param3.zw)
#define MOVE_TIME    (g_param4.x)
#define RED_TIME     (g_param4.y)
#define GOAL_TIME    (g_param4.z)
#define RED_CELL     (g_param4.w)

// マスの種類(Hackable::NodeType の並びと同じ)
#define TYPE_NONE    0
#define TYPE_OPEN    1
#define TYPE_GOAL    2
#define TYPE_RED     3
#define TYPE_SPECIAL 4

static const float3 kCyan    = float3(0.10, 0.85, 1.00);
static const float3 kPanel   = float3(0.015, 0.035, 0.075);
static const float3 kNone    = float3(0.30, 0.42, 0.55);
static const float3 kOpen    = float3(0.10, 0.80, 1.00);
static const float3 kGoal    = float3(0.20, 1.00, 0.45);
static const float3 kRed     = float3(1.00, 0.12, 0.30);
static const float3 kSpecial = float3(1.00, 0.68, 0.12);

// 角丸四角形までの符号付き距離(内側が負)
float SdRoundBox(float2 p, float2 halfSize, float r)
{
    float2 q = abs(p) - halfSize + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

// 線分abまでの距離。hには線分上のどこに近いか(0～1)が入る
float SdSegment(float2 p, float2 a, float2 b, out float h)
{
    float2 pa = p - a;
    float2 ba = b - a;
    h = saturate(dot(pa, ba) / max(dot(ba, ba), 0.0001));
    return length(pa - ba * h);
}

float3 TypeColor(int type)
{
    float3 color = kNone;
    if (type == TYPE_OPEN)         color = kOpen;
    else if (type == TYPE_GOAL)    color = kGoal;
    else if (type == TYPE_RED)     color = kRed;
    else if (type == TYPE_SPECIAL) color = kSpecial;
    return color;
}

float4 main(PS_INPUT input) : SV_TARGET0
{
    const float2 p = input.uv * RT_SIZE;   // レンダーターゲット上のピクセル座標
    const float t = TIME;

    // ---------- 背景パネル ----------
    const float2 halfRt = RT_SIZE * 0.5;
    const float dPanel = SdRoundBox(p - halfRt, halfRt - 4.0, 14.0);
    const float panelMask = saturate(0.5 - dPanel);

    float3 col = kPanel;
    float alpha = 0.82 * panelMask;

    // グリッド線(16px間隔)
    const float2 gf = frac(p / 16.0);
    const float2 gd = min(gf, 1.0 - gf) * 16.0;
    const float grid = 1.0 - saturate(min(gd.x, gd.y));
    col += kCyan * grid * 0.07;

    // 上から下へ流れる走査帯(3秒周期)
    const float sweepY = frac(t / 3.0) * (RT_SIZE.y + 80.0) - 40.0;
    col += kCyan * exp(-pow((p.y - sweepY) / 14.0, 2.0)) * 0.10;

    // 細かい走査線
    col *= 0.92 + 0.08 * sin(p.y * 3.14159);

    // パネルの縁の光
    const float edge = exp(-abs(dPanel) / 2.0);
    col += kCyan * edge * 0.55;
    float glow = edge * 0.6;

    // ---------- マス ----------
    const float2 c = (p - BOARD_ORIGIN) / CELL_PX;
    if (all(c >= 0.0) && all(c < BOARD_CELLS))
    {
        const float2 idx = floor(c);
        const int index = (int)(idx.y * BOARD_CELLS.x + idx.x);
        const float4 cell = g_cells[index];
        const int type = (int)(cell.x + 0.5);

        const float2 local = (frac(c) - 0.5) * CELL_PX;    // マスの中心からの位置(px)
        const float2 inner = CELL_PX * 0.5 - 4.0;          // マスの半分の大きさ(隙間を引いたもの)
        const float d = SdRoundBox(local, inner, 6.0);
        const float inMask = saturate(0.5 - d);
        const float3 base = TypeColor(type);

        // 通過済みなら光る。踏んだ瞬間に一度フラッシュする
        const bool visited = cell.y >= 0.0;
        const float since = t - cell.y;
        const float lit = visited ? saturate(since / 0.15) : 0.0;
        const float flash = visited ? exp(-since * 10.0) : 0.0;

        float fill = (type == TYPE_NONE) ? 0.04 : 0.20;
        fill = lerp(fill, 0.70, lit);
        float border = (type == TYPE_NONE) ? 0.45 : 0.9;
        border = lerp(border, 1.3, lit);

        // 中心ほど明るいグラデーション
        const float shade = 1.0 - 0.45 * saturate(length(local / inner));

        float3 cellCol = base * fill * shade;
        float extra = 0.0;

        if (type == TYPE_RED)
        {
            // ハザード縞＋ゆっくり脈打つ
            const float stripe = step(0.5, frac((local.x + local.y) / 12.0 + t * 0.4));
            const float pulse = 0.75 + 0.25 * sin(t * 4.0);
            cellCol *= (0.55 + 0.45 * stripe) * pulse;
            border *= pulse;
            // 踏んだ直後は激しく点滅
            const float hit = (abs(RED_CELL - index) < 0.5) ? saturate(1.0 - (t - RED_TIME) / 0.5) : 0.0;
            cellCol += kRed * hit * step(0.5, frac(t * 15.0)) * 0.8;
        }
        else if (type == TYPE_GOAL)
        {
            // 外へ広がる波紋
            const float r = length(local) / inner.x;
            const float wave = frac(t * 0.7);
            extra += exp(-pow((r - wave * 1.2) * 7.0, 2.0)) * (1.0 - wave) * 0.9;
        }
        else if (type == TYPE_SPECIAL)
        {
            // 縁を光の点が周回する
            const float ang = atan2(local.y, local.x);
            float diff = abs(frac((ang - t * 3.0) / 6.28318 + 0.5) - 0.5) * 6.28318;
            border *= 0.5 + exp(-pow(diff * 2.0, 2.0)) * 2.5;
        }

        const float rim = exp(-abs(d) / 1.2);
        cellCol += base * rim * border;
        cellCol += base * extra * inMask;
        cellCol += float3(1.0, 1.0, 1.0) * flash * 0.7 * inMask;

        col += cellCol;
        glow += (fill * inMask + rim * border + flash * inMask) * 0.6;
    }

    // ---------- 経路ライン ----------
    {
        float dMin = 1e5;
        float along = 0.0;      // 経路のスタートからの距離(マス数)
        const int segNum = (int)PATH_COUNT - 1;
        [loop]
        for (int k = 0; k < segNum; k++)
        {
            const float2 a = (g_path[k].xy + 0.5) * CELL_PX + BOARD_ORIGIN;
            const float2 b = (g_path[k + 1].xy + 0.5) * CELL_PX + BOARD_ORIGIN;
            float h;
            const float dist = SdSegment(p, a, b, h);
            if (dist < dMin)
            {
                dMin = dist;
                along = k + h;
            }
        }
        if (segNum > 0)
        {
            // スタートから先頭へデータが流れる破線
            const float dash = 0.5 + 0.5 * sin(along * CELL_PX * 0.25 - t * 14.0);
            const float core = exp(-pow(dMin / 2.0, 2.0));
            const float halo = exp(-dMin / 7.0) * 0.35;
            const float3 lineCol = float3(0.65, 1.0, 1.0);
            col += lineCol * (core * (0.6 + 0.6 * dash) + halo);
            glow += core + halo;
        }
    }

    // ---------- カーソル(四隅のカギ括弧) ----------
    {
        const float2 center = (CURSOR + 0.5) * CELL_PX + BOARD_ORIGIN;
        const float2 q = abs(p - center);
        const float bump = exp(-(t - MOVE_TIME) * 12.0) * 5.0;   // 動いた直後に少し広がる
        const float s = CELL_PX * 0.5 + 2.0 + 1.5 * sin(t * 5.0) + bump;
        const float len = CELL_PX * 0.2;
        const float w = 1.6;
        const float onX = (abs(q.x - s) < w && q.y > s - len && q.y < s + w) ? 1.0 : 0.0;
        const float onY = (abs(q.y - s) < w && q.x > s - len && q.x < s + w) ? 1.0 : 0.0;
        const float bracket = max(onX, onY);
        col += float3(0.85, 1.0, 1.0) * bracket * 1.2;
        glow += bracket;
    }

    // ---------- 残り時間ゲージ ----------
    {
        const float2 gp = (p - GAUGE_ORIGIN) / GAUGE_SIZE;
        if (all(gp >= 0.0) && all(gp <= 1.0))
        {
            const float segs = 20.0;
            const float fromBottom = 1.0 - gp.y;
            const float segIdx = floor(fromBottom * segs);
            const float segF = frac(fromBottom * segs);
            const float inSeg = step(0.15, segF) * step(segF, 0.85) * step(0.12, gp.x) * step(gp.x, 0.88);
            const float filled = step((segIdx + 0.5) / segs, TIME_RATE);

            // 残り25%を切ったら赤く点滅
            const bool low = TIME_RATE < 0.25;
            const float3 gaugeCol = low ? kRed * (0.6 + 0.4 * step(0.5, frac(t * 3.0))) : kCyan;
            col += gaugeCol * inSeg * lerp(0.08, 1.0, filled);
            glow += inSeg * filled * 0.8;
        }
        // ゲージの枠
        const float2 gHalf = GAUGE_SIZE * 0.5;
        const float dg = SdRoundBox(p - (GAUGE_ORIGIN + gHalf), gHalf, 4.0);
        const float gEdge = exp(-abs(dg) / 1.0);
        col += kCyan * gEdge * 0.4;
        glow += gEdge * 0.4;
    }

    alpha = saturate(alpha + glow * 0.5);
    return float4(saturate(col), alpha);
}
