#pragma once
#include "Component.h"
#include <vector>
#include "Utility/Vector2Int.h"
#include "Utility/Vector3.h"
#include <functional>
#include <string>
#include <optional>
#include "Game/SpecialNodes.h"

class Hackable :
    public Component
{
public:
    enum class NodeType
    {
        None,   // 何もない
        Open,   // オープンノード(青マス)
        Goal,   // ゴールノード
        Red,    // 赤マス(通ったら最初から)
        Special,    // 特殊ノード(種類はSpecialNodes::Typeで指定)
    };

    struct NodeData
    {
        NodeType type = NodeType::None;
        SpecialNodes::Type special = SpecialNodes::Type::None;
    };

    struct HackedData
    {
        int damage = 0;
        std::vector<SpecialNodes::Type> specials;
    };

    struct Info
    {
        std::function<void(HackedData)> func;
        Vector3 hackLocalPos;
    };

    // 盤面で起きた出来事(描画の演出用)
    enum class BoardEvent
    {
        None,
        Move,   // 進んだ
        Back,   // 戻った
        HitRed, // 赤マスを踏んでやり直し
        Goal,   // ゴールしてハッキング成功
    };

    // 描画に必要な盤面の情報(HackBoardRendererに渡す)
    struct BoardView
    {
        const std::vector<std::vector<NodeData>>* board = nullptr;
        const std::vector<Vector2Int>* path = nullptr;  // 通った経路(最後が今いるマス)
        Vector2Int start;
        Vector2Int goal;
        Vector2Int hitRedPos;   // 最後に踏んだ赤マスの位置
        float timeRate = 0.0f;  // ハッキング残り時間の割合(0～1)
    };


public:
    Hackable();
    ~Hackable();

    void Init();
    // 常に更新されるUpdate
    void Update(float timeScale);
    // ハッキング中のみ更新されるUpdate。ハッキング成功時はHackedDataが返り、そうでないときはstd::nulloptが返る。
    std::optional<HackedData> UpdateHacking();

    // 描画用の盤面情報を作る
    BoardView MakeView() const;
    // 最後に起きた出来事を取り出す(取り出したらNoneに戻る)
    BoardEvent PopEvent();

    void SetInfo(const Info& info) { m_info = info; }

    bool IsHacked() const { return m_hackFrame > 0; }

    const Vector3& GetHackLocalPos() const { return m_info.hackLocalPos; }

    // 無効にするとハッキング対象から外れる
    void SetEnable(bool isEnable) { m_isEnable = isEnable; }
    bool IsEnable() const { return m_isEnable; }

    // CSVから盤面データを読み込む。読み込めたらtrue
    bool LoadData(const std::wstring& filePath);

    // 特殊ノードの種類と盤面のバージョンを受け取る　バージョンが違う時だけ盤面を作り直す
    void SetSpecialNodes(const std::vector<SpecialNodes::Type>& specialNodes, int version);

private:
    // CSVから読み込んだ盤面の設定(Initのたびにここから盤面を作り直す)
    // LoadDataを呼ばなかった場合は初期値の4x4の盤面になる
    struct BoardData
    {
        Vector2Int size = { 4,4 };              // 盤面のサイズ
        Vector2Int startPos = { 0,0 };          // 開始位置(S)
        Vector2Int goalPos = { 2,2 };           // ゴール位置(G)
        int blueNum = 2;                        // 青マスの数
        int redNum = 0;                         // 赤マスの数
        std::vector<Vector2Int> redCandidates;  // 赤マスが置かれる可能性のある位置(r)
    };

private:
    void Move();

private:
    BoardData m_boardData;
    std::vector<std::vector<NodeData>> m_board;
    std::vector<Vector2Int> m_pos;
    float m_hackFrame = 0.0f;
    Info m_info;
    bool m_isEnable = true;
    // 盤面に出す特殊ノードの種類
    std::vector<SpecialNodes::Type> m_specialNodes;
    // 最後に受け取った特殊ノードの種類のバージョン
    int m_version = -1; // 最初に必ず初期化するため-1にしておく
    // 最後に起きた出来事
    BoardEvent m_event = BoardEvent::None;
    // 最後に踏んだ赤マスの位置(描画の演出用)
    Vector2Int m_hitRedPos;
};

