#include "../Application.h"
#include "../UIManager.h"
#include <imgui.h>

#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <string>

std::vector<std::string> g_List1 = { //not very stylish but simple
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
    "rnbqkbnr/pppppppp/8/8/2P5/8/PP1PPPPP/RNBQKBNR b KQkq c3 0 1",
    "rnbqkbnr/pppp1ppp/4p3/8/2P5/8/PP1PPPPP/RNBQKBNR w KQkq - 0 2",
    "rnbqkbnr/pppp1ppp/4p3/8/2P5/6P1/PP1PPP1P/RNBQKBNR b KQkq - 0 2",
    "rnbqkbnr/ppp2ppp/4p3/3p4/2P5/6P1/PP1PPP1P/RNBQKBNR w KQkq d6 0 3",
    "rnbqkbnr/ppp2ppp/4p3/3p4/2P5/6P1/PP1PPPBP/RNBQK1NR b KQkq - 1 3",
    "rnbqkb1r/ppp2ppp/4pn2/3p4/2P5/6P1/PP1PPPBP/RNBQK1NR w KQkq - 2 4",
    "rnbqkb1r/ppp2ppp/4pn2/3p4/2P5/5NP1/PP1PPPBP/RNBQK2R b KQkq - 3 4",
    "rnbqkb1r/ppp2ppp/4pn2/8/2Pp4/5NP1/PP1PPPBP/RNBQK2R w KQkq - 0 5",
    "rnbqkb1r/ppp2ppp/4pn2/8/2Pp4/5NP1/PP1PPPBP/RNBQ1RK1 b kq - 1 5",
    "r1bqkb1r/ppp2ppp/2n1pn2/8/2Pp4/5NP1/PP1PPPBP/RNBQ1RK1 w kq - 2 6",
    "r1bqkb1r/ppp2ppp/2n1pn2/8/2Pp4/4PNP1/PP1P1PBP/RNBQ1RK1 b kq - 0 6",
    "r1bqk2r/ppp1bppp/2n1pn2/8/2Pp4/4PNP1/PP1P1PBP/RNBQ1RK1 w kq - 1 7",
    "r1bqk2r/ppp1bppp/2n1pn2/8/2Pp4/3PPNP1/PP3PBP/RNBQ1RK1 b kq - 0 7",
    "r1bqk2r/ppp1bppp/2n1pn2/8/2P5/3PpNP1/PP3PBP/RNBQ1RK1 w kq - 0 8",
    "r1bqk2r/ppp1bppp/2n1pn2/8/2P5/3PBNP1/PP3PBP/RN1Q1RK1 b kq - 0 8",
    "r1bqk2r/ppp1bppp/2n2n2/4p3/2P5/3PBNP1/PP3PBP/RN1Q1RK1 w kq - 0 9",
    "r1bqk2r/ppp1bppp/2n2n2/4p3/2P5/2NPBNP1/PP3PBP/R2Q1RK1 b kq - 1 9",
    "r1bq1rk1/ppp1bppp/2n2n2/4p3/2P5/2NPBNP1/PP3PBP/R2Q1RK1 w - - 2 10",
    "r1bq1rk1/ppp1bppp/2n2n2/4p3/2P5/2NPBNP1/PP3PBP/R2QR1K1 b - - 3 10",
    "r1bq1rk1/ppp1bpp1/2n2n1p/4p3/2P5/2NPBNP1/PP3PBP/R2QR1K1 w - - 0 11",
    "r1bq1rk1/ppp1bpp1/2n2n1p/4p3/2P5/P1NPBNP1/1P3PBP/R2QR1K1 b - - 0 11",
    "r1bq1rk1/1pp1bpp1/2n2n1p/p3p3/2P5/P1NPBNP1/1P3PBP/R2QR1K1 w - a6 0 12",
    "r1bq1rk1/1pp1bpp1/2n2n1p/p3p3/2P5/P1NPBNPP/1P3PB1/R2QR1K1 b - - 0 12",
    "r2q1rk1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1P3PB1/R2QR1K1 w - - 1 13",
    "r2q1rk1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1P3PBK/R2QR3 b - - 2 13",
    "1r1q1rk1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1P3PBK/R2QR3 w - - 3 14",
    "1r1q1rk1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1PQ2PBK/R3R3 b - - 4 14",
    "1r1qr1k1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1PQ2PBK/R3R3 w - - 5 15",
    "1r1qr1k1/1pp1bpp1/2n1bn1p/pN2p3/2P5/P2PBNPP/1PQ2PBK/R3R3 b - - 6 15",
    "1r1qr1k1/1pp1bpp1/2n2n1p/pN2pb2/2P5/P2PBNPP/1PQ2PBK/R3R3 w - - 7 16",
    "1r1qr1k1/1pp1bpp1/2n2n1p/pN2pb2/2P5/P2PBNPP/1PQ2PBK/3RR3 b - - 8 16",
    "1r1qr1k1/1ppnbpp1/2n4p/pN2pb2/2P5/P2PBNPP/1PQ2PBK/3RR3 w - - 9 17",
    "1r1qr1k1/1ppnbpp1/2n4p/pN2pb2/2P5/P2PBNPP/1P1Q1PBK/3RR3 b - - 10 17",
    "1r1qr1k1/1ppnbpp1/2n3bp/pN2p3/2P5/P2PBNPP/1P1Q1PBK/3RR3 w - - 11 18",
    "1r1qr1k1/1ppnbpp1/2n3bp/pN2p3/2PP4/P3BNPP/1P1Q1PBK/3RR3 b - - 0 18",
    "1r1qr1k1/1ppnbpp1/2n3bp/pN6/2PPp3/P3BNPP/1P1Q1PBK/3RR3 w - - 0 19",
    "1r1qr1k1/1ppnbpp1/2n3bp/pN6/2PPp3/P3B1PP/1P1Q1PBK/3RR1N1 b - - 1 19",
    "1r1qr1k1/1pp1bpp1/1nn3bp/pN6/2PPp3/P3B1PP/1P1Q1PBK/3RR1N1 w - - 2 20",
    "1r1qr1k1/1pp1bpp1/1nn3bp/pN6/2PPp3/P1Q1B1PP/1P3PBK/3RR1N1 b - - 3 20",
    "1r1qr1k1/1pp2pp1/1nn2bbp/pN6/2PPp3/P1Q1B1PP/1P3PBK/3RR1N1 w - - 4 21",
    "1r1qr1k1/1pp2pp1/1nn2bbp/pN6/2PPp3/P3B1PP/1PQ2PBK/3RR1N1 b - - 5 21",
    "1r1qr1k1/1pp2pp1/1nn2bbp/1N6/p1PPp3/P3B1PP/1PQ2PBK/3RR1N1 w - - 0 22",
    "1r1qr1k1/1pp2pp1/1nn2bbp/1N6/p1PPp3/P3B1PP/1PQ1NPBK/3RR3 b - - 1 22",
    "1r1qr1k1/1pp2pp1/1nn3bp/1N4b1/p1PPp3/P3B1PP/1PQ1NPBK/3RR3 w - - 2 23",
    "1r1qr1k1/1pp2pp1/1nn3bp/1N4b1/p1PPpN2/P3B1PP/1PQ2PBK/3RR3 b - - 3 23",
    "1r1qr1k1/1pp2pp1/1nn3bp/1N6/p1PPpb2/P3B1PP/1PQ2PBK/3RR3 w - - 0 24",
    "1r1qr1k1/1pp2pp1/1nn3bp/1N6/p1PPpB2/P5PP/1PQ2PBK/3RR3 b - - 0 24",
    "2rqr1k1/1pp2pp1/1nn3bp/1N6/p1PPpB2/P5PP/1PQ2PBK/3RR3 w - - 1 25",
    "2rqr1k1/1pp2pp1/1nn3bp/1N6/p1PPpB2/P1Q3PP/1P3PBK/3RR3 b - - 2 25",
    "1nrqr1k1/1pp2pp1/1n4bp/1N6/p1PPpB2/P1Q3PP/1P3PBK/3RR3 w - - 3 26",
    "1nrqr1k1/1pp2pp1/1n4bp/1N1P4/p1P1pB2/P1Q3PP/1P3PBK/3RR3 b - - 0 26",
    "1nr1r1k1/1ppq1pp1/1n4bp/1N1P4/p1P1pB2/P1Q3PP/1P3PBK/3RR3 w - - 1 27",
    "1nr1r1k1/1ppq1pp1/1n1P2bp/1N6/p1P1pB2/P1Q3PP/1P3PBK/3RR3 b - - 0 27",
    "1nr1r1k1/1p1q1pp1/1n1P2bp/1Np5/p1P1pB2/P1Q3PP/1P3PBK/3RR3 w - c6 0 28",
    "1nr1r1k1/1pNq1pp1/1n1P2bp/2p5/p1P1pB2/P1Q3PP/1P3PBK/3RR3 b - - 1 28",
    "1nr2rk1/1pNq1pp1/1n1P2bp/2p5/p1P1pB2/P1Q3PP/1P3PBK/3RR3 w - - 2 29",
    "1nr2rk1/1pNq1pp1/1n1P2bp/2p5/p1P1BB2/P1Q3PP/1P3P1K/3RR3 b - - 0 29",
    "2r2rk1/1pNq1pp1/1nnP2bp/2p5/p1P1BB2/P1Q3PP/1P3P1K/3RR3 w - - 1 30",
    "2r2rk1/1pNq1pp1/1nnP2bp/2p5/p1P2B2/P1Q3PP/1P3PBK/3RR3 b - - 2 30",
    "3r1rk1/1pNq1pp1/1nnP2bp/2p5/p1P2B2/P1Q3PP/1P3PBK/3RR3 w - - 3 31",
    "3r1rk1/1p1q1pp1/1nnP2bp/2pN4/p1P2B2/P1Q3PP/1P3PBK/3RR3 b - - 4 31",
    "3r1rk1/1p1q1pp1/2nP2bp/2pn4/p1P2B2/P1Q3PP/1P3PBK/3RR3 w - - 0 32",
    "3r1rk1/1p1q1pp1/2nP2bp/2pP4/p4B2/P1Q3PP/1P3PBK/3RR3 b - - 0 32",
    "1n1r1rk1/1p1q1pp1/3P2bp/2pP4/p4B2/P1Q3PP/1P3PBK/3RR3 w - - 1 33",
    "1n1r1rk1/1p1q1pp1/3P2bp/2QP4/p4B2/P5PP/1P3PBK/3RR3 b - - 0 33",
    "1nr2rk1/1p1q1pp1/3P2bp/2QP4/p4B2/P5PP/1P3PBK/3RR3 w - - 1 34",
    "1nr2rk1/1p1q1pp1/3P2bp/3P4/p2Q1B2/P5PP/1P3PBK/3RR3 b - - 2 34",
    "2r2rk1/1p1q1pp1/n2P2bp/3P4/p2Q1B2/P5PP/1P3PBK/3RR3 w - - 3 35",
    "2r2rk1/1p1qRpp1/n2P2bp/3P4/p2Q1B2/P5PP/1P3PBK/3R4 b - - 4 35",
    "2r2rk1/1p2Rpp1/n2P2bp/1q1P4/p2Q1B2/P5PP/1P3PBK/3R4 w - - 5 36",
    "2r2rk1/1p1PRpp1/n5bp/1q1P4/p2Q1B2/P5PP/1P3PBK/3R4 b - - 0 36",
    "5rk1/1p1PRpp1/n5bp/1q1P4/p1rQ1B2/P5PP/1P3PBK/3R4 w - - 1 37",
    "5rk1/1p1PRpp1/n5bp/1q1P4/p1r2B2/P3Q1PP/1P3PBK/3R4 b - - 2 37",
    "5rk1/1p1PRpp1/n5bp/1q1P4/p4B2/P3Q1PP/1Pr2PBK/3R4 w - - 3 38",
    "5rk1/1p1PRpp1/n2B2bp/1q1P4/p7/P3Q1PP/1Pr2PBK/3R4 b - - 4 38",
    "5rk1/1p1PR1p1/n2B1pbp/1q1P4/p7/P3Q1PP/1Pr2PBK/3R4 w - - 0 39",
    "5rk1/1p1P2R1/n2B1pbp/1q1P4/p7/P3Q1PP/1Pr2PBK/3R4 b - - 0 39"};

void UIManager::RenderDatabasePanel(bool *show) {
    //static bool gameStarted = false;
    Application& application = Application::Get();
    if (!*show)
        return;

    ImGui::Begin("Database", show); //big database

    if (!m_GameStateManager->m_gameStarted) {

        if (ImGui::Button("List 1")) {
            m_GameStateManager->m_BoardFENprev.clear();
            m_GameStateManager->m_BoardFENidx = 0;
            m_GameStateManager->m_Board.Reset();
            m_GameStateManager->m_BoardFEN = Board::StartFen;
            m_GameStateManager->m_BoardFENprev = g_List1;
            m_GameStateManager->m_gameStarted = true;
            m_GameStateManager->m_KingCheck = 0;


            if (application.m_RunningEngine) {
                application.m_RunningEngine->Stop();
                application.m_RunningEngine.reset();
                application.m_RunningEngine = nullptr;
            } 
            //s_SelectedEngine = m_Engines.end();
            m_GameStateManager->m_playAgainstEngine = false;

        }
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("Ding vs. Gukesh");
            ImGui::EndTooltip();
        }
    }else {

        ImGui::Text("Ding Liren (w) vs. Gukesh Dommaraju (b)");
        ImGui::TableNextColumn();
        ImGui::Text("FIDE World Championship 2024 Singapur Game 12");
        ImGui::Separator();

        if (ImGui::BeginTable("Game", 2, ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            if (ImGui::Button("<-")) {
                if (m_GameStateManager->m_BoardFENidx > 0) {
                    std::string prevFEN = m_GameStateManager->m_BoardFENprev[m_GameStateManager->m_BoardFENidx-1];
                    m_GameStateManager->m_Board.FromFEN(prevFEN);
                    m_GameStateManager->m_BoardFEN = prevFEN;
                    if (application.m_RunningEngine)
                        application.m_RunningEngine->SetPosition(prevFEN, 0);
                    m_GameStateManager->m_BoardFENidx -= 1;
                }
            }
            if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("backward");
                    ImGui::EndTooltip();
            }
            ImGui::TableNextColumn();
            if (ImGui::Button("->")) {
                if (m_GameStateManager->m_BoardFENidx < m_GameStateManager->m_BoardFENprev.size() - 1) {
                    m_GameStateManager->m_Board.FromFEN(m_GameStateManager->m_BoardFENprev[m_GameStateManager->m_BoardFENidx + 1]);
                    if (application.m_RunningEngine)
                        application.m_RunningEngine->SetPosition(m_GameStateManager->m_BoardFENprev[m_GameStateManager->m_BoardFENidx + 1], 0);
                        m_GameStateManager->m_BoardFENidx += 1;
                }
            }
            if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("forward");
                    ImGui::EndTooltip();
            }
            ImGui::EndTable();
        }
        ImGui::Separator();
        ImGui::TableNextColumn();
        if (ImGui::Button("Cancel")) {
            m_GameStateManager->m_gameStarted = false;
        }
    }
    ImGui::End();
}


/*
std::vector<std::string> g_List2 = { //not very stylish but simple
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
    "rnbqkbnr/pppppppp/8/8/2P5/8/PP1PPPPP/RNBQKBNR b KQkq c3 0 1",
    "rnbqkbnr/pppp1ppp/4p3/8/2P5/8/PP1PPPPP/RNBQKBNR w KQkq - 0 2",
    "rnbqkbnr/pppp1ppp/4p3/8/2P5/6P1/PP1PPP1P/RNBQKBNR b KQkq - 0 2",
    "rnbqkbnr/ppp2ppp/4p3/3p4/2P5/6P1/PP1PPP1P/RNBQKBNR w KQkq d6 0 3",
    "rnbqkbnr/ppp2ppp/4p3/3p4/2P5/6P1/PP1PPPBP/RNBQK1NR b KQkq - 1 3",
    "rnbqkb1r/ppp2ppp/4pn2/3p4/2P5/6P1/PP1PPPBP/RNBQK1NR w KQkq - 2 4",
    "rnbqkb1r/ppp2ppp/4pn2/3p4/2P5/5NP1/PP1PPPBP/RNBQK2R b KQkq - 3 4",
    "rnbqkb1r/ppp2ppp/4pn2/8/2Pp4/5NP1/PP1PPPBP/RNBQK2R w KQkq - 0 5",
    "rnbqkb1r/ppp2ppp/4pn2/8/2Pp4/5NP1/PP1PPPBP/RNBQ1RK1 b kq - 1 5",
    "r1bqkb1r/ppp2ppp/2n1pn2/8/2Pp4/5NP1/PP1PPPBP/RNBQ1RK1 w kq - 2 6",
    "r1bqkb1r/ppp2ppp/2n1pn2/8/2Pp4/4PNP1/PP1P1PBP/RNBQ1RK1 b kq - 0 6",
    "r1bqk2r/ppp1bppp/2n1pn2/8/2Pp4/4PNP1/PP1P1PBP/RNBQ1RK1 w kq - 1 7",
    "r1bqk2r/ppp1bppp/2n1pn2/8/2Pp4/3PPNP1/PP3PBP/RNBQ1RK1 b kq - 0 7",
    "r1bqk2r/ppp1bppp/2n1pn2/8/2P5/3PpNP1/PP3PBP/RNBQ1RK1 w kq - 0 8",
    "r1bqk2r/ppp1bppp/2n1pn2/8/2P5/3PBNP1/PP3PBP/RN1Q1RK1 b kq - 0 8",
    "r1bqk2r/ppp1bppp/2n2n2/4p3/2P5/3PBNP1/PP3PBP/RN1Q1RK1 w kq - 0 9",
    "r1bqk2r/ppp1bppp/2n2n2/4p3/2P5/2NPBNP1/PP3PBP/R2Q1RK1 b kq - 1 9",
    "r1bq1rk1/ppp1bppp/2n2n2/4p3/2P5/2NPBNP1/PP3PBP/R2Q1RK1 w - - 2 10",
    "r1bq1rk1/ppp1bppp/2n2n2/4p3/2P5/2NPBNP1/PP3PBP/R2QR1K1 b - - 3 10",
    "r1bq1rk1/ppp1bpp1/2n2n1p/4p3/2P5/2NPBNP1/PP3PBP/R2QR1K1 w - - 0 11",
    "r1bq1rk1/ppp1bpp1/2n2n1p/4p3/2P5/P1NPBNP1/1P3PBP/R2QR1K1 b - - 0 11",
    "r1bq1rk1/1pp1bpp1/2n2n1p/p3p3/2P5/P1NPBNP1/1P3PBP/R2QR1K1 w - a6 0 12",
    "r1bq1rk1/1pp1bpp1/2n2n1p/p3p3/2P5/P1NPBNPP/1P3PB1/R2QR1K1 b - - 0 12",
    "r2q1rk1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1P3PB1/R2QR1K1 w - - 1 13",
    "r2q1rk1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1P3PBK/R2QR3 b - - 2 13",
    "1r1q1rk1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1P3PBK/R2QR3 w - - 3 14",
    "1r1q1rk1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1PQ2PBK/R3R3 b - - 4 14",
    "1r1qr1k1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1PQ2PBK/R3R3 w - - 5 15",
    "1r1qr1k1/1pp1bpp1/2n1bn1p/pN2p3/2P5/P2PBNPP/1PQ2PBK/R3R3 b - - 6 15",
    "1r1qr1k1/1pp1bpp1/2n2n1p/pN2pb2/2P5/P2PBNPP/1PQ2PBK/R3R3 w - - 7 16",
    "1r1qr1k1/1pp1bpp1/2n2n1p/pN2pb2/2P5/P2PBNPP/1PQ2PBK/3RR3 b - - 8 16",
    "1r1qr1k1/1ppnbpp1/2n4p/pN2pb2/2P5/P2PBNPP/1PQ2PBK/3RR3 w - - 9 17",
    "1r1qr1k1/1ppnbpp1/2n4p/pN2pb2/2P5/P2PBNPP/1P1Q1PBK/3RR3 b - - 10 17",
    "1r1qr1k1/1ppnbpp1/2n3bp/pN2p3/2P5/P2PBNPP/1P1Q1PBK/3RR3 w - - 11 18",
    "1r1qr1k1/1ppnbpp1/2n3bp/pN2p3/2PP4/P3BNPP/1P1Q1PBK/3RR3 b - - 0 18",
    "1r1qr1k1/1ppnbpp1/2n3bp/pN6/2PPp3/P3BNPP/1P1Q1PBK/3RR3 w - - 0 19",
    "1r1qr1k1/1ppnbpp1/2n3bp/pN6/2PPp3/P3B1PP/1P1Q1PBK/3RR1N1 b - - 1 19",
    "1r1qr1k1/1pp1bpp1/1nn3bp/pN6/2PPp3/P3B1PP/1P1Q1PBK/3RR1N1 w - - 2 20",
    "1r1qr1k1/1pp1bpp1/1nn3bp/pN6/2PPp3/P1Q1B1PP/1P3PBK/3RR1N1 b - - 3 20",
    "1r1qr1k1/1pp2pp1/1nn2bbp/pN6/2PPp3/P1Q1B1PP/1P3PBK/3RR1N1 w - - 4 21",
    "1r1qr1k1/1pp2pp1/1nn2bbp/pN6/2PPp3/P3B1PP/1PQ2PBK/3RR1N1 b - - 5 21",
    "1r1qr1k1/1pp2pp1/1nn2bbp/1N6/p1PPp3/P3B1PP/1PQ2PBK/3RR1N1 w - - 0 22",
    "1r1qr1k1/1pp2pp1/1nn2bbp/1N6/p1PPp3/P3B1PP/1PQ1NPBK/3RR3 b - - 1 22",
    "1r1qr1k1/1pp2pp1/1nn3bp/1N4b1/p1PPp3/P3B1PP/1PQ1NPBK/3RR3 w - - 2 23",
    "1r1qr1k1/1pp2pp1/1nn3bp/1N4b1/p1PPpN2/P3B1PP/1PQ2PBK/3RR3 b - - 3 23",
    "1r1qr1k1/1pp2pp1/1nn3bp/1N6/p1PPpb2/P3B1PP/1PQ2PBK/3RR3 w - - 0 24",
    "1r1qr1k1/1pp2pp1/1nn3bp/1N6/p1PPpB2/P5PP/1PQ2PBK/3RR3 b - - 0 24",
    "2rqr1k1/1pp2pp1/1nn3bp/1N6/p1PPpB2/P5PP/1PQ2PBK/3RR3 w - - 1 25",
    "2rqr1k1/1pp2pp1/1nn3bp/1N6/p1PPpB2/P1Q3PP/1P3PBK/3RR3 b - - 2 25",
    "1nrqr1k1/1pp2pp1/1n4bp/1N6/p1PPpB2/P1Q3PP/1P3PBK/3RR3 w - - 3 26",
    "1nrqr1k1/1pp2pp1/1n4bp/1N1P4/p1P1pB2/P1Q3PP/1P3PBK/3RR3 b - - 0 26",
    "1nr1r1k1/1ppq1pp1/1n4bp/1N1P4/p1P1pB2/P1Q3PP/1P3PBK/3RR3 w - - 1 27",
    "1nr1r1k1/1ppq1pp1/1n1P2bp/1N6/p1P1pB2/P1Q3PP/1P3PBK/3RR3 b - - 0 27",
    "1nr1r1k1/1p1q1pp1/1n1P2bp/1Np5/p1P1pB2/P1Q3PP/1P3PBK/3RR3 w - c6 0 28",
    "1nr1r1k1/1pNq1pp1/1n1P2bp/2p5/p1P1pB2/P1Q3PP/1P3PBK/3RR3 b - - 1 28",
    "1nr2rk1/1pNq1pp1/1n1P2bp/2p5/p1P1pB2/P1Q3PP/1P3PBK/3RR3 w - - 2 29",
    "1nr2rk1/1pNq1pp1/1n1P2bp/2p5/p1P1BB2/P1Q3PP/1P3P1K/3RR3 b - - 0 29",
    "2r2rk1/1pNq1pp1/1nnP2bp/2p5/p1P1BB2/P1Q3PP/1P3P1K/3RR3 w - - 1 30",
    "2r2rk1/1pNq1pp1/1nnP2bp/2p5/p1P2B2/P1Q3PP/1P3PBK/3RR3 b - - 2 30",
    "3r1rk1/1pNq1pp1/1nnP2bp/2p5/p1P2B2/P1Q3PP/1P3PBK/3RR3 w - - 3 31",
    "3r1rk1/1p1q1pp1/1nnP2bp/2pN4/p1P2B2/P1Q3PP/1P3PBK/3RR3 b - - 4 31",
    "3r1rk1/1p1q1pp1/2nP2bp/2pn4/p1P2B2/P1Q3PP/1P3PBK/3RR3 w - - 0 32",
    "3r1rk1/1p1q1pp1/2nP2bp/2pP4/p4B2/P1Q3PP/1P3PBK/3RR3 b - - 0 32",
    "1n1r1rk1/1p1q1pp1/3P2bp/2pP4/p4B2/P1Q3PP/1P3PBK/3RR3 w - - 1 33",
    "1n1r1rk1/1p1q1pp1/3P2bp/2QP4/p4B2/P5PP/1P3PBK/3RR3 b - - 0 33",
    "1nr2rk1/1p1q1pp1/3P2bp/2QP4/p4B2/P5PP/1P3PBK/3RR3 w - - 1 34",
    "1nr2rk1/1p1q1pp1/3P2bp/3P4/p2Q1B2/P5PP/1P3PBK/3RR3 b - - 2 34",
    "2r2rk1/1p1q1pp1/n2P2bp/3P4/p2Q1B2/P5PP/1P3PBK/3RR3 w - - 3 35",
    "2r2rk1/1p1qRpp1/n2P2bp/3P4/p2Q1B2/P5PP/1P3PBK/3R4 b - - 4 35",
    "2r2rk1/1p2Rpp1/n2P2bp/1q1P4/p2Q1B2/P5PP/1P3PBK/3R4 w - - 5 36",
    "2r2rk1/1p1PRpp1/n5bp/1q1P4/p2Q1B2/P5PP/1P3PBK/3R4 b - - 0 36",
    "5rk1/1p1PRpp1/n5bp/1q1P4/p1rQ1B2/P5PP/1P3PBK/3R4 w - - 1 37",
    "5rk1/1p1PRpp1/n5bp/1q1P4/p1r2B2/P3Q1PP/1P3PBK/3R4 b - - 2 37",
    "5rk1/1p1PRpp1/n5bp/1q1P4/p4B2/P3Q1PP/1Pr2PBK/3R4 w - - 3 38",
    "5rk1/1p1PRpp1/n2B2bp/1q1P4/p7/P3Q1PP/1Pr2PBK/3R4 b - - 4 38",
    "5rk1/1p1PR1p1/n2B1pbp/1q1P4/p7/P3Q1PP/1Pr2PBK/3R4 w - - 0 39",
    "5rk1/1p1P2R1/n2B1pbp/1q1P4/p7/P3Q1PP/1Pr2PBK/3R4 b - - 0 39"};

void Application::RenderDatabasePanel(bool *show) {
    //static bool gameStarted = false;

    if (!*show)
        return;

    ImGui::Begin("Database", show); //big database

    if (!m_gameStarted) {

        if (ImGui::Button("List 1")) {
            m_BoardFENprev.clear();
            m_BoardFENidx = 0;
            m_Board.Reset();
            m_BoardFEN = Board::StartFen;
            m_BoardFENprev = g_List2;
            m_gameStarted = true;
            m_KingCheck = 0;


            if (m_RunningEngine) {
                m_RunningEngine->Stop();
                m_RunningEngine.reset();
                m_RunningEngine = nullptr;
            } 
            //s_SelectedEngine = m_Engines.end();
            m_playAgainstEngine = false;

        }
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("Ding vs. Gukesh");
            ImGui::EndTooltip();
        }
    }else {

        ImGui::Text("Ding Liren (w) vs. Gukesh Dommaraju (b)");
        ImGui::TableNextColumn();
        ImGui::Text("FIDE World Championship 2024 Singapur Game 12");
        ImGui::Separator();

        if (ImGui::BeginTable("Game", 2, ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            if (ImGui::Button("<-")) {
                if (m_BoardFENidx > 0) {
                    std::string prevFEN = m_BoardFENprev[m_BoardFENidx-1];
                    m_Board.FromFEN(prevFEN);
                    m_BoardFEN = prevFEN;
                    if (m_RunningEngine)
                        m_RunningEngine->SetPosition(prevFEN, 0);
                    m_BoardFENidx -= 1;
                }
            }
            if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("backward");
                    ImGui::EndTooltip();
            }
            ImGui::TableNextColumn();
            if (ImGui::Button("->")) {
                if (m_BoardFENidx < m_BoardFENprev.size() - 1) {
                    m_Board.FromFEN(m_BoardFENprev[m_BoardFENidx + 1]);
                    if (m_RunningEngine)
                        m_RunningEngine->SetPosition(m_BoardFENprev[m_BoardFENidx + 1], 0);
                    m_BoardFENidx += 1;
                }
            }
            if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("forward");
                    ImGui::EndTooltip();
            }
            ImGui::EndTable();
        }
        ImGui::Separator();
        ImGui::TableNextColumn();
        if (ImGui::Button("Cancel")) {
            m_gameStarted = false;
        }
    }
    ImGui::End();
}*/