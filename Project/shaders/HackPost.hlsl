// ハッキング盤面のポストエフェクト
// 盤面を描いたレンダーターゲットを画面に描くときに、色ズレ・グリッチ・フラッシュ・起動演出をかける

// DxLibの2D用頂点シェーダーの出力と並びを合わせる(先頭のSV_POSITIONを省くとUVがずれて0になる)
struct PS_INPUT
{
    float4 pos  : SV_POSITION;
    float4 dif  : COLOR0;
    float4 spc  : COLOR1;
    float2 uv   : TEXCOORD0;
    float2 uv1  : TEXCOORD1;
};

SamplerState g_sampler : register(s0);
Texture2D    g_texture : register(t0);

// C++側の HackBoardRenderer::PostCB と並びを合わせること
cbuffer PostCB : register(b4)
{
    float4 g_param0;    // x:時間(秒)  y:グリッチの強さ  z:フラッシュの強さ  w:起動演出の進み具合(0～1)
    float4 g_param1;    // xy:テクスチャ上のUVの最大値  zw:レンダーターゲットのサイズ(px)
};

#define TIME    (g_param0.x)
#define GLITCH  (g_param0.y)
#define FLASH   (g_param0.z)
#define BOOT    (g_param0.w)
#define UV_MAX  (g_param1.xy)
#define RT_SIZE (g_param1.zw)

float Hash(float n)
{
    return frac(sin(n * 12.9898) * 43758.5453);
}

float4 main(PS_INPUT input) : SV_TARGET0
{
    // 0～1に直したUV(テクスチャが2のべき乗サイズでも扱えるようにする)
    float2 uv = input.uv / UV_MAX;

    // 起動演出：上から順に表示していく
    if (uv.y > BOOT) discard;

    // グリッチ：横帯ごとに左右へずらす
    const float band = floor(uv.y * 24.0) + floor(TIME * 30.0) * 7.0;
    const float on = step(0.45, Hash(band + 3.1));
    uv.x += (Hash(band) - 0.5) * 0.10 * GLITCH * on;

    // 色ズレ(常に少しだけ＋グリッチ中は大きく)
    const float ab = 1.2 / RT_SIZE.x + GLITCH * 0.015;
    const float4 cR = g_texture.Sample(g_sampler, (uv + float2(ab, 0.0)) * UV_MAX);
    const float4 cG = g_texture.Sample(g_sampler, uv * UV_MAX);
    const float4 cB = g_texture.Sample(g_sampler, (uv - float2(ab, 0.0)) * UV_MAX);

    float3 col = float3(cR.r, cG.g, cB.b);
    float alpha = max(max(cR.a, cG.a), cB.a);

    // グリッチ中は赤っぽくなる
    col += float3(1.0, 0.0, 0.2) * GLITCH * 0.35 * alpha;

    // ゴール時の白フラッシュ
    col += FLASH * 0.8 * alpha;

    // 起動演出の先端の光るライン
    const float front = exp(-abs(uv.y - BOOT) * 90.0) * step(BOOT, 0.999);
    col += float3(0.4, 1.0, 1.0) * front;
    alpha = saturate(alpha + front);

    return float4(saturate(col), alpha);
}
