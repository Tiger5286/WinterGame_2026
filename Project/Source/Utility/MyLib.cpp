#include "MyLib.h"
#include "DxLib.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <cassert>
#include <fstream>
#include <sstream>
#include "Utility/Matrix4x4.h"

float MyLib::GetAngleDiff(float angle1, float angle2)
{
	float diff = angle1 - angle2 - DX_TWO_PI_F;
	while (diff > DX_PI_F) diff -= DX_TWO_PI_F;
	while (diff < -DX_PI_F) diff += DX_TWO_PI_F;
	return diff;
}

MyLib::RayCapsuleResult MyLib::CheckHitLineCapsule(const Vector3& bottom, const Vector3& top, const float radius, const Vector3& start, const Vector3& end)
{
    // ヒットしない場合の初期値を設定する。
    // 指定された半径が負なら形状として扱えないため、このままヒットなしで返す。
    RayCapsuleResult result;
    result.hitPos = Vector3::Zero();
    // start-endの線分と、カプセル中心線bottom-topの最短距離を保存する。
    // distはカプセルの表面までの距離ではなく、カプセル中心線までの距離。
    result.dist = Segment_Segment_MinLength(start, end, bottom, top);
    if (radius < 0.0f) return result;

    // 線分上の点は start + line * t と表せる。t が0ならstart、1ならend。
    // axisはカプセルの中心線で、bottomからtopへ向かうベクトル。
    const Vector3 line = end - start;
    const Vector3 axis = top - bottom;
    const float axisLengthSq = axis.SquaredLength();

    // 線分の始点からカプセル中心線への最近点を求める。
    // 最近点までの距離が半径以内なら、始点はすでにカプセル内部にある。
    // この場合は「線分がカプセル内から始まった」としてstartを返す。
    // bottomからtopまでのどの位置が中心線上の最近点かを表す係数。
    // 0より小さい場合はbottom、1より大きい場合はtopが最近点になる。
    float axisT = 0.0f;
    if (axisLengthSq > 0.0f)
    {
        // start-bottomを軸に射影して係数を求め、有限な中心線の範囲[0, 1]に制限する。
        axisT = std::clamp((start - bottom).Dot(axis) / axisLengthSq, 0.0f, 1.0f);
    }
    // 求めた係数から中心線上の最近点を復元し、始点との距離を調べる。
    const Vector3 closestAxisPoint = bottom + axis * axisT;
    if ((start - closestAxisPoint).SquaredLength() <= radius * radius)
    {
        result.isHit = true;
        result.hitPos = start;
        return result;
    }

    // 交点候補のうち最も線分の始点に近いものを保存する。
    // 線分のパラメータtは小さいほど始点に近い。
    float nearestT = (std::numeric_limits<float>::max)();
    // 球との交点候補を受け取る処理。
    // 0 <= t <= 1 の候補だけが有限線分上にあり、最小のtを更新する。
    const auto acceptSphereRoot = [&](float t)
    {
        if (t >= 0.0f && t <= 1.0f && t < nearestT) nearestT = t;
    };
    // a*t^2 + b*t + c = 0 を解き、得られた解をacceptRootに渡す。
    // aが0以下なら二次方程式として解けないため候補はない。
    const auto solveQuadratic = [&](float a, float b, float c, const auto& acceptRoot)
    {
        if (a <= 0.0f) return;
        // 判別式が負なら交点はない。浮動小数点誤差で接線の判別式が
        // ごく小さな負値になる場合に備え、スケールに応じた許容誤差を設ける。
        float discriminant = b * b - 4.0f * a * c;
        const float tolerance = 1.0e-6f * (b * b + std::abs(4.0f * a * c) + 1.0f);
        if (discriminant < -tolerance) return;
        // 許容誤差内の負値は接線として扱い、平方根が計算できるよう0に丸める。
        discriminant = (std::max)(discriminant, 0.0f);
        const float root = std::sqrt(discriminant);
        const float denominator = 2.0f * a;
        acceptRoot((-b - root) / denominator);
        acceptRoot((-b + root) / denominator);
    };

    // カプセル中央の円柱側面との交点を求める。
    // 線分と中心線の軸方向成分を取り除くと、軸に垂直な平面での
    // 「半径radiusの円」と「線分」の交差問題になる。
    if (axisLengthSq > 0.0f)
    {
        // 線分の始点とカプセル軸のbottomとの差。
        const Vector3 offset = start - bottom;
        // linePerpとoffsetPerpは、それぞれlineとoffsetから軸方向成分を除いたベクトル。
        const Vector3 linePerp = line - axis * (line.Dot(axis) / axisLengthSq);
        const Vector3 offsetPerp = offset - axis * (offset.Dot(axis) / axisLengthSq);
        // |offsetPerp + t * linePerp|^2 = radius^2 を展開して二次方程式にする。
        const float a = linePerp.SquaredLength();
        const float b = 2.0f * offsetPerp.Dot(linePerp);
        const float c = offsetPerp.SquaredLength() - radius * radius;
        // 円柱を無限に延ばした側面との交点を求める。
        // その後、交点がbottomからtopまでの有限な円柱部分にあるか確認する。
        solveQuadratic(a, b, c, [&](float t)
        {
            if (t < 0.0f || t > 1.0f || t >= nearestT) return;
            // 候補tから線分上の交点を求め、軸方向への射影位置を調べる。
            const Vector3 point = start + line * t;
            const float projection = (point - bottom).Dot(axis) / axisLengthSq;
            if (projection >= 0.0f && projection <= 1.0f) nearestT = t;
        });
    }

    // カプセル両端の半球部分との交点を求める。
    // 球との交点を調べれば端の丸い部分を扱える。bottomとtopが同じ位置なら、
    // 円柱側面はなく、この球判定によって半径radiusの球として判定される。
    // 球との交差では、|start + t*line - center|^2 = radius^2 を解く。
    const float lineLengthSq = line.SquaredLength();
    const auto checkEndSphere = [&](const Vector3& center)
    {
        const Vector3 offset = start - center;
        solveQuadratic(lineLengthSq, 2.0f * offset.Dot(line),
            offset.SquaredLength() - radius * radius, acceptSphereRoot);
    };
    checkEndSphere(bottom);
    checkEndSphere(top);

    // 円柱側面または端の球のいずれかに有効な交点があれば、
    // 最も小さいtを使って線分上の最初のヒット位置を復元する。
    if (nearestT != (std::numeric_limits<float>::max)())
    {
        result.isHit = true;
        result.hitPos = start + line * nearestT;
    }
    return result;
}

MyLib::RayCapsuleResult MyLib::CheckHitLineSphere(const Vector3& pos, const float radius, const Vector3& start, const Vector3& end)
{
    RayCapsuleResult result;
    result.hitPos = Vector3::Zero();
    const Vector3 segment = end - start;
    const float segmentLengthSq = segment.SquaredLength();
    const float closestT = segmentLengthSq > 0.0f
        ? std::clamp((pos - start).Dot(segment) / segmentLengthSq, 0.0f, 1.0f)
        : 0.0f;
    result.dist = (start + segment * closestT - pos).Length();
    if (radius < 0.0f) return result;

    const Vector3 line = end - start;
    const Vector3 offset = start - pos;
    const float radiusSq = radius * radius;

    // 始点が球の内側（または表面上）なら、始点をヒット位置として返す。
    if (offset.SquaredLength() <= radiusSq)
    {
        result.isHit = true;
        result.hitPos = start;
        return result;
    }

    // 線分上の点 start + t * line が球面上にある条件を解く。
    // 線分上にある解だけを採用し、始点に最も近い交点を返す。
    const float a = line.SquaredLength();
    if (a <= 0.0f) return result;

    const float b = 2.0f * offset.Dot(line);
    const float c = offset.SquaredLength() - radiusSq;
    float discriminant = b * b - 4.0f * a * c;
    const float tolerance = 1.0e-6f * (b * b + std::abs(4.0f * a * c) + 1.0f);
    if (discriminant < -tolerance) return result;
    discriminant = (std::max)(discriminant, 0.0f);

    const float root = std::sqrt(discriminant);
    const float denominator = 2.0f * a;
    const float t1 = (-b - root) / denominator;
    const float t2 = (-b + root) / denominator;
    float hitT = (std::numeric_limits<float>::max)();
    if (t1 >= 0.0f && t1 <= 1.0f) hitT = t1;
    if (t2 >= 0.0f && t2 <= 1.0f && t2 < hitT) hitT = t2;

    if (hitT != (std::numeric_limits<float>::max)())
    {
        result.isHit = true;
        result.hitPos = start + line * hitT;
    }
    return result;
}

std::vector<std::vector<std::wstring>> MyLib::LoadCSV(const std::wstring& filePath)
{
    // 読み込んだ値を入れておく変数を準備
    std::vector<std::vector<std::wstring>> table;

    // ファイルを開く
    const int handle = FileRead_open(filePath.c_str());
    if (handle == 0 || handle == -1)    // 正しくファイルが開けなかったら終了
    {
        assert(false && "LoadCSV() : ファイルが正しく開けませんでした");
        return table;
    }

    // 文字コードをUTF8に設定する
    FileRead_set_format(handle, DX_CHARCODEFORMAT_UTF8);

    // 準備した変数に読み込んだ値を格納する
    // 行ごとの配列
    std::vector<std::wstring> lines;
    // 読み終わるまでループする
    while (FileRead_eof(handle) == 0)
    {
        // 行を一時的に保存しておく変数
        wchar_t buffer[1024];
        // 1行読み込む
        FileRead_gets(buffer, 1024, handle);
        // 行の配列に入れる
        lines.push_back(buffer);
    }
    // BOMをチェックしてあったら消す
    if (!lines.empty() && lines[0][0] == L'\uFEFF')
    {
        lines[0].erase(0, 1);
    }
    // 1行ずつ取り出してカンマを分ける
    for (const std::wstring& line : lines)
    {
        // 行に何もないなら飛ばす
        if (line.empty()) continue;
        // 行の頭が#なら飛ばす
        if (line[0] == '#') continue;

        std::wstringstream ss(line);
        std::wstring cell;
        std::vector<std::wstring> row;
        // カンマ区切りで取り出す
        while (std::getline(ss, cell, L','))
        {
            row.push_back(cell);
        }
        // 最後のセルが空白なら空白じゃなくなるまで後ろから消す
        while (!row.empty() && row.back().empty())
        {
            row.pop_back();
        }
        // 行が空なら追加しない
        if (row.empty()) continue;
        // 変数に追加する
        table.push_back(row);
    }

    // ファイルを閉じる
    FileRead_close(handle);

    return table;
}

void MyLib::DrawCircle3D(const Vector3& pos, const float radius, const int divNum, const unsigned int color)
{
    for (int i = 0; i < divNum; i++)
    {
        Vector3 tempV = Vector3::Front() * Matrix4x4::GetRotY(DX_PI_F * 2 / divNum * i) * radius;
        Vector3 tempV2 = Vector3::Front() * Matrix4x4::GetRotY(DX_PI_F * 2 / divNum * (i + 1)) * radius;
        DrawLine3D((pos + tempV).ToDxLib(), (pos + tempV2).ToDxLib(), color);
    }
}

void MyLib::DrawFan3D(const Vector3& pos, float angle, float fanAngle, float radius, int divNum, unsigned int color)
{
    Vector3 lineVec1 = Vector3::Back() * Matrix4x4::GetRotY(fanAngle) * Matrix4x4::GetRotY(angle) * radius;
    Vector3 lineVec2 = Vector3::Back() * Matrix4x4::GetRotY(-fanAngle) * Matrix4x4::GetRotY(angle) * radius;
    Vector3 lineVec3 = Vector3::Back() * Matrix4x4::GetRotY(angle) * radius;
    DrawLine3D(pos.ToDxLib(), (pos + lineVec1).ToDxLib(), color);
    DrawLine3D(pos.ToDxLib(), (pos + lineVec2).ToDxLib(), color);
    DrawLine3D(pos.ToDxLib(), (pos + lineVec3).ToDxLib(), color);

    const auto theta = fanAngle / divNum;
    for (int i = 0; i < divNum; i++)
    {
        Vector3 tempV = lineVec2 * Matrix4x4::GetRotY(theta * i);
        Vector3 tempV2 = lineVec2 * Matrix4x4::GetRotY(theta * (i + 1));
        DrawLine3D((pos + tempV).ToDxLib(), (pos + tempV2).ToDxLib(), color);

        tempV = lineVec1 * Matrix4x4::GetRotY(-theta * i);
        tempV2 = lineVec1 * Matrix4x4::GetRotY(-theta * (i + 1));
        DrawLine3D((pos + tempV).ToDxLib(), (pos + tempV2).ToDxLib(), color);
    }
}

float MyLib::DegreeToRadian(float digree)
{
    return digree / 180 * DX_PI_F;
}

float MyLib::RadianToDegree(float radian)
{
    return radian * 180 / DX_PI_F;
}

Vector3 MyLib::ReadVector3(const std::vector<std::wstring>& row, int index)
{
    if (index + 2 >= row.size())
    {
        assert(false && "MyLib::ReadVector3() : 要素外アクセスしようとしています");
        return Vector3::Zero();
    }
    return { std::stof(row[index]),std::stof(row[index + 1]),std::stof(row[index + 2]) };
}

bool MyLib::CheckFrameTriggered(float nowFrame, float prevFrame, float checkFrame)
{
    return nowFrame >= checkFrame && prevFrame < checkFrame;
}