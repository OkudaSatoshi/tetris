#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <ctime>
#include <string>
#include <vector>

// ゲームの状態を定義
enum class GameState {
    Title,
    DifficultySelection,
    Settings,
    Playing,
    Paused,
    GameOver
};

// 難易度を定義
enum class Difficulty {
    Easy,
    Normal,
    Hard
};

// フィールドのサイズ（セル単位）
const int FIELD_WIDTH = 10;
const int FIELD_HEIGHT = 20;

// 1マスのサイズ（ピクセル単位）
const int TILE_SIZE = 32;

// ゲームの盤面。0は空、1-7はブロックの色に対応
int field[FIELD_HEIGHT][FIELD_WIDTH] = {0};

// 各ブロックの座標を管理するための構造体
struct Point {
    int x, y;
};

// グローバル変数
Point current_piece[4];
int color_num;
int score;
float delay; // 落下速度
Difficulty currentDifficulty;
float bgmVolume = 100.0f;
float sfxVolume = 100.0f;


// テトリミノの形状データ (7種類、各4ブロックの相対座標) x,y,x,y
Point figures[7][4] = {
    {{0,1}, {1,1}, {2,1}, {3,1}}, // I
    {{1,0}, {0,1}, {1,1}, {2,1}}, // T
    {{0,0}, {1,0}, {0,1}, {1,1}}, // O
    {{0,0}, {1,0}, {1,1}, {2,1}}, // Z
    {{1,0}, {2,0}, {0,1}, {1,1}}, // S
    {{2,0}, {0,1}, {1,1}, {2,1}}, // L
    {{0,0}, {0,1}, {1,1}, {2,1}}, // J
};

// ブロックの色
sf::Color colors[8] = {
    sf::Color(40, 40, 40),   // 0: 背景色
    sf::Color::Cyan,         // 1: I
    sf::Color::Magenta,      // 2: T
    sf::Color::Yellow,       // 3: O
    sf::Color::Red,          // 4: Z
    sf::Color::Green,        // 5: S
    sf::Color(255, 165, 0),  // 6: L (Orange)
    sf::Color::Blue          // 7: J
};

// 移動先の座標が有効かチェックする
bool check(Point piece[4]) {
    for (int i = 0; i < 4; i++) {
        if (piece[i].x < 0 || piece[i].x >= FIELD_WIDTH || piece[i].y >= FIELD_HEIGHT) {
            return false; // 盤面の外側
        }
        if (piece[i].y >= 0 && field[piece[i].y][piece[i].x]) {
            return false;
        }
    }
    return true;
}

// ゲームの状態をリセットする関数
void resetGame() {
    // 難易度に応じて落下速度を設定
    switch (currentDifficulty) {
        case Difficulty::Easy:
            delay = 1.0f; // delayはテトリミノが一マス移動する時間
            break;
        case Difficulty::Normal:
            delay = 0.5f;
            break;
        case Difficulty::Hard:
            delay = 0.4f;
            break;
    }

    for (int i = 0; i < FIELD_HEIGHT; i++) {
        for (int j = 0; j < FIELD_WIDTH; j++) {
            field[i][j] = 0;
        }
    }
    score = 0;

    int n = rand() % 7;
    color_num = n + 1;
    for (int i = 0; i < 4; i++) {
        current_piece[i].x = figures[n][i].x + FIELD_WIDTH / 2 - 1;
        current_piece[i].y = figures[n][i].y;
    }
}


int main()
{
    srand(time(0)); // 引数への書き込みを行わず、戻り値として経過秒数を返すだけ
    sf::RenderWindow window(sf::VideoMode(FIELD_WIDTH * TILE_SIZE + 200, FIELD_HEIGHT * TILE_SIZE), "Tetris");
    window.setVerticalSyncEnabled(true); // 垂直同期を有効化
    sf::RectangleShape tile(sf::Vector2f(TILE_SIZE - 1, TILE_SIZE - 1));

    sf::Font font;
    if (!font.loadFromFile("fonts/Kazesawa-ExtraLight.ttf")) {
        return -1;
    }

    // --- オーディオの準備 ---
    sf::Music bgm;
    if (!bgm.openFromFile("audio/tetris.ogg")) return -1;
    bgm.setLoop(true);

    sf::SoundBuffer selection_buffer;
    if (!selection_buffer.loadFromFile("audio/selection.wav")) return -1;
    sf::Sound selection_sound(selection_buffer);

    sf::SoundBuffer game_over_buffer;
    if (!game_over_buffer.loadFromFile("audio/GameOverYeah.ogg")) return -1;
    sf::Sound game_over_sound(game_over_buffer);

    // 初期音量を設定
    bgm.setVolume(bgmVolume);
    selection_sound.setVolume(sfxVolume);
    game_over_sound.setVolume(sfxVolume);

    // --- UI要素の準備 ---
    sf::Text score_text("", font, 32);
    score_text.setFillColor(sf::Color::White);
    score_text.setPosition(FIELD_WIDTH * TILE_SIZE + 20, 30);

    // TODO: getLocalBoundsを変数に入れる scopeだけ作る
    sf::Text title_text("TETRIS", font, 80);
    title_text.setOrigin(title_text.getLocalBounds().width / 2, title_text.getLocalBounds().height / 2);
    title_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f - 150);

    sf::Text start_game_text("Start Game", font, 32);
    start_game_text.setOrigin(start_game_text.getLocalBounds().width / 2, start_game_text.getLocalBounds().height / 2);
    start_game_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f - 50);

    sf::Text options_text("Options", font, 32);
    options_text.setOrigin(options_text.getLocalBounds().width / 2, options_text.getLocalBounds().height / 2);
    options_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f);

    sf::Text difficulty_title("Select Difficulty", font, 48);
    difficulty_title.setOrigin(difficulty_title.getLocalBounds().width / 2, difficulty_title.getLocalBounds().height / 2);
    difficulty_title.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f - 150);

    sf::Text easy_text("Easy", font, 32);
    easy_text.setOrigin(easy_text.getLocalBounds().width / 2, easy_text.getLocalBounds().height / 2);
    easy_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f - 50);

    sf::Text normal_text("Normal", font, 32);
    normal_text.setOrigin(normal_text.getLocalBounds().width / 2, normal_text.getLocalBounds().height / 2);
    normal_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f);

    sf::Text hard_text("Hard", font, 32);
    hard_text.setOrigin(hard_text.getLocalBounds().width / 2, hard_text.getLocalBounds().height / 2);
    hard_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f + 50);

    sf::Text settings_title("Options", font, 48);
    settings_title.setOrigin(settings_title.getLocalBounds().width / 2, settings_title.getLocalBounds().height / 2);
    settings_title.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f - 150);

    sf::Text bgm_volume_text("", font, 32);
    sf::Text sfx_volume_text("", font, 32);

    sf::Text back_text("Back", font, 32);
    back_text.setOrigin(back_text.getLocalBounds().width / 2, back_text.getLocalBounds().height / 2);
    back_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f + 100);

    sf::Text game_over_text("GAME OVER", font, 80);
    game_over_text.setOrigin(game_over_text.getLocalBounds().width / 2, game_over_text.getLocalBounds().height / 2);
    game_over_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f - 150);

    sf::Text retry_text("Retry", font, 32);
    retry_text.setOrigin(retry_text.getLocalBounds().width / 2, retry_text.getLocalBounds().height / 2);

    sf::Text back_to_title_text("Back to Title", font, 32);
    back_to_title_text.setOrigin(back_to_title_text.getLocalBounds().width / 2, back_to_title_text.getLocalBounds().height / 2);

    sf::Text paused_text("PAUSED", font, 80);
    paused_text.setOrigin(paused_text.getLocalBounds().width / 2, paused_text.getLocalBounds().height / 2);
    paused_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f - 150);

    sf::Text resume_text("Continue", font, 32);
    resume_text.setOrigin(resume_text.getLocalBounds().width / 2, resume_text.getLocalBounds().height / 2);

    sf::RectangleShape overlay(sf::Vector2f(window.getSize()));
    overlay.setFillColor(sf::Color(0, 0, 0, 150));

    // --- ゲーム変数 ---
    GameState currentState = GameState::Title;
    GameState lastState = GameState::Title;
    int selectedTitleIndex = 0;
    int selectedDifficultyIndex = 0;
    int selectedSettingsIndex = 0;
    int selectedGameOverIndex = 0;
    int selectedPauseIndex = 0;
    Point backup[4];
    int dx = 0; // delta xの略称 水平方向の変化量
    bool rotate = false;
    bool hard_drop = false;

    sf::Clock clock;
    float timer = 0;
    sf::Clock fade_clock;

    while (window.isOpen())
    {
        if (currentState == GameState::Playing && lastState != GameState::Playing) {
            bgm.play();
        }
        else if (currentState != GameState::Playing && bgm.getStatus() == sf::Music::Playing) {
            bgm.stop();
        }
        lastState = currentState;

        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed) window.close();

            if (event.type == sf::Event::KeyPressed) {
                switch (currentState) {
                    case GameState::Title:
                        if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::Down) {
                            selectedTitleIndex = (selectedTitleIndex + 1) % 2;
                            selection_sound.play();
                        }

                        if (event.key.code == sf::Keyboard::Return) {
                            if (selectedTitleIndex == 0) currentState = GameState::DifficultySelection;
                            else currentState = GameState::Settings;
                        }
                        break;
                    case GameState::DifficultySelection:
                        if (event.key.code == sf::Keyboard::Up) {
                            selectedDifficultyIndex = (selectedDifficultyIndex + 2) % 3;
                            selection_sound.play();
                        }
                        if (event.key.code == sf::Keyboard::Down) {
                            selectedDifficultyIndex = (selectedDifficultyIndex + 1) % 3;
                            selection_sound.play();
                        }
                        if (event.key.code == sf::Keyboard::Return) {
                            currentDifficulty = static_cast<Difficulty>(selectedDifficultyIndex);
                            resetGame();
                            currentState = GameState::Playing;
                        }
                        break;
                    case GameState::Settings:
                        if (event.key.code == sf::Keyboard::Up) {
                            selectedSettingsIndex = (selectedSettingsIndex + 2) % 3;
                            selection_sound.play();
                        }
                        if (event.key.code == sf::Keyboard::Down) {
                            selectedSettingsIndex = (selectedSettingsIndex + 1) % 3;
                            selection_sound.play();
                        }

                        if (selectedSettingsIndex == 0) { // BGM Volume
                            float oldVolume = bgmVolume;
                            if (event.key.code == sf::Keyboard::Left) bgmVolume = std::max(0.0f, bgmVolume - 10.0f); // 下限
                            if (event.key.code == sf::Keyboard::Right) bgmVolume = std::min(100.0f, bgmVolume + 10.0f); // 上限
                            if (oldVolume != bgmVolume) {
                                bgm.setVolume(bgmVolume);
                                selection_sound.play();
                            }
                        } else if (selectedSettingsIndex == 1) { // SFX Volume
                            float oldVolume = sfxVolume;
                            if (event.key.code == sf::Keyboard::Left) sfxVolume = std::max(0.0f, sfxVolume - 10.0f);
                            if (event.key.code == sf::Keyboard::Right) sfxVolume = std::min(100.0f, sfxVolume + 10.0f);
                            if (oldVolume != sfxVolume) {
                                selection_sound.setVolume(sfxVolume);
                                game_over_sound.setVolume(sfxVolume);
                                selection_sound.play();
                            }
                        }

                        if (event.key.code == sf::Keyboard::Return && selectedSettingsIndex == 2) { // Back to Title
                            currentState = GameState::Title;
                        }
                        break;
                    case GameState::Playing:
                        if (event.key.code == sf::Keyboard::Left) dx = -1;
                        else if (event.key.code == sf::Keyboard::Right) dx = 1;
                        else if (event.key.code == sf::Keyboard::Up) rotate = true;
                        else if (event.key.code == sf::Keyboard::Return) hard_drop = true;
                        else if (event.key.code == sf::Keyboard::Escape) currentState = GameState::Paused;
                        break;
                    case GameState::Paused:
                        if (event.key.code == sf::Keyboard::Escape) currentState = GameState::Playing;
                        if (event.key.code == sf::Keyboard::Up) {
                            selectedPauseIndex = (selectedPauseIndex + 2) % 3;
                            selection_sound.play();
                        }
                        if (event.key.code == sf::Keyboard::Down) {
                            selectedPauseIndex = (selectedPauseIndex + 1) % 3;
                            selection_sound.play();
                        }
                        if (event.key.code == sf::Keyboard::Return) {
                            if (selectedPauseIndex == 0) currentState = GameState::Playing; // Continue
                            else if (selectedPauseIndex == 1) { resetGame(); currentState = GameState::Playing; } // Retry
                            else currentState = GameState::Title; // Back to Title
                        }
                        break;
                    case GameState::GameOver:
                        if (fade_clock.getElapsedTime().asSeconds() > 2.0f) {
                            if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::Down) {
                                selectedGameOverIndex = (selectedGameOverIndex + 1) % 2;
                                selection_sound.play();
                            }
                            if (event.key.code == sf::Keyboard::Return) {
                                if (selectedGameOverIndex == 0) { resetGame(); currentState = GameState::Playing; } // Retry
                                else { currentState = GameState::Title; } // Back to Title
                            }
                        }
                        break;
                }
            }
        }
        // TODO: timeが関数と被る
        if (currentState == GameState::Playing) {
            float time = clock.getElapsedTime().asSeconds();
            clock.restart();
            timer += time;

            for (int i = 0; i < 4; i++) backup[i] = current_piece[i];
            for (int i = 0; i < 4; i++) current_piece[i].x += dx;
            if (!check(current_piece)) for (int i = 0; i < 4; i++) current_piece[i] = backup[i];
            dx = 0;

            if (rotate) {
                Point p = current_piece[1];
                for (int i = 0; i < 4; i++) {
                    int x = current_piece[i].y - p.y, y = current_piece[i].x - p.x;
                    current_piece[i].x = p.x - x;
                    current_piece[i].y = p.y + y;
                }
                if (!check(current_piece)) for (int i = 0; i < 4; i++) current_piece[i] = backup[i];
            }
            rotate = false;

            if (hard_drop) {
                while(check(current_piece)) for (int i = 0; i < 4; i++) current_piece[i].y++;
                for (int i = 0; i < 4; i++) current_piece[i].y--; // whileループを抜けたとき、ピースは無効な位置にあるから、1段上に戻す
                timer = delay;
            }
            hard_drop = false; // hard_dropのフラグをリセット

            if (timer > delay) { // 通常の落下
                for (int i = 0; i < 4; i++) backup[i] = current_piece[i];
                for (int i = 0; i < 4; i++) current_piece[i].y += 1;

                if (!check(current_piece)) {
                    for (int i = 0; i < 4; i++) field[backup[i].y][backup[i].x] = color_num;

                    int k = FIELD_HEIGHT - 1;
                    for (int i = FIELD_HEIGHT - 1; i > 0; i--) {
                        int count = 0; // countでその行にいくつブロックが埋まっているか数える
                        for (int j = 0; j < FIELD_WIDTH; j++) {
                            if (field[i][j]) count++;
                            field[k][j] = field[i][j];
                        }
                        if (count < FIELD_WIDTH) k--;
                        else score += 100;
                    }

                    int n = rand() % 7; // テトリミノの生成
                    color_num = n + 1;
                    for (int i = 0; i < 4; i++) {
                        current_piece[i].x = figures[n][i].x + FIELD_WIDTH / 2 - 1;
                        current_piece[i].y = figures[n][i].y;
                    }

                    if (!check(current_piece)) {
                        bgm.stop();
                        game_over_sound.play();
                        currentState = GameState::GameOver;
                        fade_clock.restart();
                    }
                }
                timer = 0;
            }
        }

        window.clear(sf::Color::Black);

        if (currentState == GameState::Title) {
            window.draw(title_text);
            start_game_text.setFillColor(selectedTitleIndex == 0 ? sf::Color::Yellow : sf::Color::White); // 条件 ? trueの時 : falseの時
            options_text.setFillColor(selectedTitleIndex == 1 ? sf::Color::Yellow : sf::Color::White);
            window.draw(start_game_text);
            window.draw(options_text);
        }
        else if (currentState == GameState::DifficultySelection) {
            window.draw(difficulty_title);
            easy_text.setFillColor(selectedDifficultyIndex == 0 ? sf::Color::Yellow : sf::Color::White);
            normal_text.setFillColor(selectedDifficultyIndex == 1 ? sf::Color::Yellow : sf::Color::White);
            hard_text.setFillColor(selectedDifficultyIndex == 2 ? sf::Color::Yellow : sf::Color::White);
            window.draw(easy_text);
            window.draw(normal_text);
            window.draw(hard_text);
        }
        else if (currentState == GameState::Settings) {
            window.draw(settings_title);

            bgm_volume_text.setString("BGM Volume: " + std::to_string((int)bgmVolume));
            sfx_volume_text.setString("SFX Volume: " + std::to_string((int)sfxVolume));

            bgm_volume_text.setOrigin(bgm_volume_text.getLocalBounds().width / 2, bgm_volume_text.getLocalBounds().height / 2);
            sfx_volume_text.setOrigin(sfx_volume_text.getLocalBounds().width / 2, sfx_volume_text.getLocalBounds().height / 2);

            bgm_volume_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f - 50);
            sfx_volume_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f);

            bgm_volume_text.setFillColor(selectedSettingsIndex == 0 ? sf::Color::Yellow : sf::Color::White);
            sfx_volume_text.setFillColor(selectedSettingsIndex == 1 ? sf::Color::Yellow : sf::Color::White);
            back_text.setFillColor(selectedSettingsIndex == 2 ? sf::Color::Yellow : sf::Color::White);

            window.draw(bgm_volume_text);
            window.draw(sfx_volume_text);
            window.draw(back_text);
        }
        else if (currentState == GameState::Playing || currentState == GameState::Paused) {
            score_text.setString("SCORE\n\n" + std::to_string(score)); // \nは改行
            window.draw(score_text);

            for (int i = 0; i < FIELD_HEIGHT; i++) {
                for (int j = 0; j < FIELD_WIDTH; j++) {
                    tile.setFillColor(colors[field[i][j]]);
                    tile.setPosition(j * TILE_SIZE, i * TILE_SIZE);
                    window.draw(tile);
                }
            }

            Point ghost_piece[4];
            for(int i=0; i<4; i++) ghost_piece[i] = current_piece[i];

            while(check(ghost_piece)) {
                for(int i=0; i<4; i++) ghost_piece[i].y++;
            }
            for(int i=0; i<4; i++) ghost_piece[i].y--; // 下がりすぎたマスを戻す

            sf::Color ghost_color = colors[color_num];
            ghost_color.a = 100;
            for (int i = 0; i < 4; i++) {
                tile.setFillColor(ghost_color);
                tile.setPosition(ghost_piece[i].x * TILE_SIZE, ghost_piece[i].y * TILE_SIZE);
                window.draw(tile);
            }

            for (int i = 0; i < 4; i++) {
                tile.setFillColor(colors[color_num]);
                tile.setPosition(current_piece[i].x * TILE_SIZE, current_piece[i].y * TILE_SIZE);
                window.draw(tile);
            }

            if (currentState == GameState::Paused) {
                window.draw(overlay);
                window.draw(paused_text);

                resume_text.setFillColor(selectedPauseIndex == 0 ? sf::Color::Yellow : sf::Color::White);
                retry_text.setFillColor(selectedPauseIndex == 1 ? sf::Color::Yellow : sf::Color::White);
                back_to_title_text.setFillColor(selectedPauseIndex == 2 ? sf::Color::Yellow : sf::Color::White);

                resume_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f - 50);
                retry_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f);
                back_to_title_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f + 50);

                window.draw(resume_text);
                window.draw(retry_text);
                window.draw(back_to_title_text);
            }
        }
        else if (currentState == GameState::GameOver) {
            score_text.setString("SCORE\n\n" + std::to_string(score));
            window.draw(score_text);
            for (int i = 0; i < FIELD_HEIGHT; i++) {
                for (int j = 0; j < FIELD_WIDTH; j++) {
                    tile.setFillColor(colors[field[i][j]]);
                    tile.setPosition(j * TILE_SIZE, i * TILE_SIZE);
                    window.draw(tile);
                }
            }
            for (int i = 0; i < 4; i++) {
                tile.setFillColor(colors[color_num]);
                tile.setPosition(current_piece[i].x * TILE_SIZE, current_piece[i].y * TILE_SIZE);
                window.draw(tile);
            }

            float fade_duration = 2.0f;
            float elapsed_time = fade_clock.getElapsedTime().asSeconds();
            sf::Uint8 alpha = static_cast<sf::Uint8>(std::min(255.0f, (elapsed_time / fade_duration) * 255.0f)); // fade out

            overlay.setFillColor(sf::Color(0, 0, 0, alpha / 2));
            window.draw(overlay);

            game_over_text.setFillColor(sf::Color(255, 255, 255, alpha));
            window.draw(game_over_text);

            if (elapsed_time > fade_duration) {
                retry_text.setFillColor(selectedGameOverIndex == 0 ? sf::Color(255, 255, 0, 255) : sf::Color(255, 255, 255, 255));
                back_to_title_text.setFillColor(selectedGameOverIndex == 1 ? sf::Color(255, 255, 0, 255) : sf::Color(255, 255, 255, 255));

                retry_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f);
                back_to_title_text.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f + 50);

                window.draw(retry_text);
                window.draw(back_to_title_text);
            }
        }

        window.display();
    }

    return 0;
}