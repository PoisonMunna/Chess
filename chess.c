#define SDL_MAIN_HANDLED // used SDL2-based application*

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <SDL2/SDL.h> //load window*
#include <SDL2/SDL_image.h> //piece image* load

#define SIZE 8
#define TILE_SIZE 95 // in px*
#define WINDOW_WIDTH (TILE_SIZE * SIZE)  //*
#define WINDOW_HEIGHT (TILE_SIZE * SIZE) //*

typedef struct
{
    int x, y; // for coordinate 0-7
} Position;

typedef struct {
    char board[SIZE][SIZE];
    bool white_turn;
    Position en_passant;         //*
    bool white_kingside_castle;  //*
    bool white_queenside_castle; //*
    bool black_kingside_castle;  //*
    bool black_queenside_castle; //*
    bool game_over;
    char winner;
    bool show_suggestions;  // New field for showing move suggestions
    Position selected;      // Currently selected piece position
} ChessGame;

typedef struct {
    Position from;
    Position to;
    char promotion; //*
} Move;

bool is_valid_move(ChessGame *game, Position from, Position to, bool check_check); // function protocol
bool is_in_check(ChessGame *game, bool white);  // function protocol

bool is_valid_position(Position pos)
{
    return pos.x >= 0 && pos.x < SIZE && pos.y >= 0 && pos.y < SIZE;
} // function protocol

void initialize_board(ChessGame *game) {
    char initial[SIZE][SIZE] = {
        {'r','n','b','q','k','b','n','r'},
        {'p','p','p','p','p','p','p','p'},
        {' ',' ',' ',' ',' ',' ',' ',' '},
        {' ',' ',' ',' ',' ',' ',' ',' '},
        {' ',' ',' ',' ',' ',' ',' ',' '},
        {' ',' ',' ',' ',' ',' ',' ',' '},
        {'P','P','P','P','P','P','P','P'},
        {'R','N','B','Q','K','B','N','R'}
    };
    memcpy(game->board, initial, sizeof(game->board)); // memcpy copy entire content of intial array of game board*
    game->white_turn = true;
    game->en_passant = (Position){-1, -1};  //*
    game->white_kingside_castle = game->white_queenside_castle = true; //*
    game->black_kingside_castle = game->black_queenside_castle = true; //*
    game->game_over = false;
    game->winner = ' ';
    game->show_suggestions = true;  // Enable move suggestions by default
    game->selected = (Position){-1, -1};
}

// full *
SDL_Texture *load_texture(SDL_Renderer *renderer, const char *file)
{ // load_texture is used to load an image file and SDL_Surface hold image memory
    SDL_Surface *surface = IMG_Load(file); // IMG_Load(file) load image from file
    if (!surface)
    {
        printf("Failed to load image %s: %s\n", file, IMG_GetError());
        return NULL;
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface); // renderer view image in board
    SDL_FreeSurface(surface);  // free surface memory when image rendered in board
    return texture;
}

// draw_board now 
// a yellow border is drawn around that square.
void draw_board(SDL_Renderer *renderer, SDL_Texture *textures[12], ChessGame *game) {
    // draw board rendering chess board in sdl2 window
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);

    SDL_Rect rect = {0, 0, TILE_SIZE, TILE_SIZE}; // making square piece

    for (int y = 0; y < SIZE; y++) {
        for (int x = 0; x < SIZE; x++) {
            rect.x = x * TILE_SIZE;
            rect.y = y * TILE_SIZE; // making 64 sq piece
            
            // Draw checkerboard pattern coloring
            SDL_SetRenderDrawColor(renderer,
                (x + y) % 2 == 0 ? 210 : 139,
                (x + y) % 2 == 0 ? 180 : 69,
                (x + y) % 2 == 0 ? 140 : 19,
                255);

                //honey oak(210, 180, 140) and mahogany(139, 69, 19)
            SDL_RenderFillRect(renderer, &rect);

             // Draw a yellow border if this square is selected
            // Highlight suggested moves fill color
            if (game->show_suggestions && game->selected.x != -1 && 
                is_valid_move(game, game->selected, (Position){x, y}, true)) {
                SDL_SetRenderDrawColor(renderer,0, 100, 0, 0.8);  //forest green
                SDL_RenderFillRect(renderer, &rect);

                //outlining color
                SDL_SetRenderDrawColor(renderer, 0, 255, 255, 255); // cyan
                SDL_RenderDrawRect(renderer, &rect);
                SDL_Rect inner = {rect.x + 1, rect.y + 1, rect.w - 2, rect.h - 2};  //border
                SDL_RenderDrawRect(renderer, &inner);
            }
            
            //  square is selected and fill color
            if (x == game->selected.x && y == game->selected.y) {
                SDL_SetRenderDrawColor(renderer, 255, 165, 0, 255); //classic orange
                SDL_RenderFillRect(renderer, &rect);

                //outlining color
                SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255); //red
                SDL_RenderDrawRect(renderer, &rect);
                SDL_Rect inner = {rect.x + 1, rect.y + 1, rect.w - 2, rect.h - 2};  //border
                SDL_RenderDrawRect(renderer, &inner);
            }
            
            // Draw the piece if present
            char p = game->board[y][x];
            if (p != ' ') {
                int idx = (islower(p) ? 6 : 0); // lower black 6 , upper white 0
                switch (tolower(p)) {
                    case 'p': idx += 0; break;
                    case 'n': idx += 1; break;
                    case 'b': idx += 2; break;
                    case 'r': idx += 3; break;
                    case 'q': idx += 4; break;
                    case 'k': idx += 5; break;
                }
                if (textures[idx]) {
                    SDL_RenderCopy(renderer, textures[idx], NULL, &rect); // peice exist then rendered
                }
            }
        }
    }
    SDL_RenderPresent(renderer); // rendered image on screen
}

char get_promotion_choice(SDL_Renderer *renderer, SDL_Texture *textures[12], ChessGame *game)
{
    char choices[] = {'q', 'r', 'b', 'n'};  //promot
    char selected = 'q'; //default
    bool chosen = false;
    SDL_Event e; //apply event

    while (!chosen)
    {
        // Draw promotion menu and its window
        SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
        SDL_RenderClear(renderer);

        SDL_Rect menu_rect = {WINDOW_WIDTH / 2 - 160, WINDOW_HEIGHT / 2 - 80, 320, 160};
        SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
        SDL_RenderFillRect(renderer, &menu_rect);

        SDL_Rect piece_rect = {0, 0, 60, 60};
        for (int i = 0; i < 4; i++)
        {
            piece_rect.x = WINDOW_WIDTH / 2 - 120 + i * 80;
            piece_rect.y = WINDOW_HEIGHT / 2 - 30;

            if (choices[i] == selected)
            {
                SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
                SDL_RenderDrawRect(renderer, &piece_rect);
            }

            int idx = (game->white_turn ? 0 : 6);
            switch (choices[i])
            {
            case 'q':
                idx += 4;
                break;
            case 'r':
                idx += 3;
                break;
            case 'b':
                idx += 2;
                break;
            case 'n':
                idx += 1;
                break;
            }
            if (textures[idx])
            {
                SDL_RenderCopy(renderer, textures[idx], NULL, &piece_rect);
            }
        }

        SDL_RenderPresent(renderer);

        //event handling
        while (SDL_PollEvent(&e)) // check event
        {
            if (e.type == SDL_QUIT) //no choice
                return 'q';
            if (e.type == SDL_KEYDOWN) //keyboard handling
            {
                switch (e.key.keysym.sym)
                {
                case SDLK_LEFT: //left arrow key
                    selected = choices[(selected == 'q') ? 3 : ((selected == 'r') ? 0 : ((selected == 'b') ? 1 : 2))];
                    break;
                case SDLK_RIGHT: //right arrow key
                    selected = choices[(selected == 'q') ? 1 : ((selected == 'r') ? 2 : ((selected == 'b') ? 3 : 0))];
                    break;
                case SDLK_RETURN: //enter key
                    chosen = true;
                    break;
                }
            }
            if (e.type == SDL_MOUSEBUTTONDOWN) //mouse handling*
            {
                int mouseX = e.button.x;
                int mouseY = e.button.y;
                for (int i = 0; i < 4; i++)
                {
                    int pieceX = WINDOW_WIDTH / 2 - 120 + i * 80;
                    int pieceY = WINDOW_HEIGHT / 2 - 30;
                    if (mouseX >= pieceX && mouseX <= pieceX + 60 &&
                        mouseY >= pieceY && mouseY <= pieceY + 60)
                    {
                        selected = choices[i];
                        chosen = true;
                    }
                }
            }
        }
    }
    return selected;
}

bool is_in_check(ChessGame *game, bool white) //bool white for white in check , false indicate black in check
{
    Position king = {-1, -1}; //false intialize
    char king_char = white ? 'K' : 'k';

    // Find the king's position
    for (int y = 0; y < SIZE; y++)
    {
        for (int x = 0; x < SIZE; x++)
        {
            if (game->board[y][x] == king_char)
            {
                king = (Position){x, y}; //true initalize
                break;}
        }
        if (king.x != -1)
            break;}
    if (king.x == -1)
        return true; // King not found; should never happen in a valid game

    // Check if any opponent piece can attack the king
    for (int y = 0; y < SIZE; y++)
    {
        for (int x = 0; x < SIZE; x++)
        {
            Position from = {x, y};  //peice place
            if (game->board[y][x] != ' ' && isupper(game->board[y][x]) != white)
            {
                if (is_valid_move(game, from, king, false))
                {
                    return true; //king under attack
                }}
        }
    }
    return false; //king safe
}

bool is_valid_move(ChessGame *game, Position from, Position to, bool check_check)
{
    if (!is_valid_position(from) || !is_valid_position(to))
        return false;
    if (from.x == to.x && from.y == to.y)
        return false;

    char piece = game->board[from.y][from.x];
    char target = game->board[to.y][to.x];
    if (piece == ' ' || isupper(piece) != game->white_turn)
        return false;  //opposite piece
    if (target != ' ' && isupper(target) == game->white_turn)
        return false;  //same color

    int dx = to.x - from.x;
    int dy = to.y - from.y;
    bool white = game->white_turn;
    char p = tolower(piece);  //movement piece

    switch (p)
    {
    case 'p':
    {
        int dir = white ? -1 : 1;
        int start_row = white ? 6 : 1;

        // Normal forward move
        if (dx == 0 && dy == dir && target == ' ')
            return true;

        // Double move from starting row
        if (dx == 0 && dy == 2 * dir && from.y == start_row &&
            game->board[from.y + dir][from.x] == ' ' && target == ' ')
            return true;

        // Capture diagonally
        if (abs(dx) == 1 && dy == dir)
        {
            if (target != ' ' && isupper(target) != white)
                return true;
            if (to.x == game->en_passant.x && to.y == game->en_passant.y)
                return true;
        }
        return false;
    }
    case 'n':
        return (abs(dx) == 1 && abs(dy) == 2) || (abs(dx) == 2 && abs(dy) == 1);
    case 'b':
    {
        if (abs(dx) != abs(dy))
            return false;
        int sx = dx > 0 ? 1 : -1;
        int sy = dy > 0 ? 1 : -1;
        for (int i = 1; i < abs(dx); i++)
        {
            if (game->board[from.y + i * sy][from.x + i * sx] != ' ')
                return false;
        }
        return true;
    }
    case 'r':
    {
        if (dx != 0 && dy != 0)
            return false;
        int sx = dx == 0 ? 0 : (dx > 0 ? 1 : -1);
        int sy = dy == 0 ? 0 : (dy > 0 ? 1 : -1);
        int steps = abs(dx + dy);
        for (int i = 1; i < steps; i++)
        {
            if (game->board[from.y + i * sy][from.x + i * sx] != ' ')
                return false;
        }
        return true;
    }
    case 'q':
    {
        if (abs(dx) == abs(dy))
        {
            int sx = dx > 0 ? 1 : -1;
            int sy = dy > 0 ? 1 : -1;
            for (int i = 1; i < abs(dx); i++)
            {
                if (game->board[from.y + i * sy][from.x + i * sx] != ' ')
                    return false;
            }
            return true;
        }
        if (dx == 0 || dy == 0)
        {
            int sx = dx == 0 ? 0 : (dx > 0 ? 1 : -1);
            int sy = dy == 0 ? 0 : (dy > 0 ? 1 : -1);
            int steps = abs(dx + dy);
            for (int i = 1; i < steps; i++)
            {
                if (game->board[from.y + i * sy][from.x + i * sx] != ' ')
                    return false;
            }
            return true;
        }
        return false;
    }
    case 'k':
    {
        if (abs(dx) <= 1 && abs(dy) <= 1)
            return true;
        // Castling:
        if (abs(dx) == 2 && dy == 0)
        {
            if (white)
            {
                if (from.y != 7 || from.x != 4)
                    return false;
                if (dx > 0)
                { // Kingside
                    return game->white_kingside_castle &&
                           game->board[7][5] == ' ' &&
                           game->board[7][6] == ' ' &&
                           !is_in_check(game, white);
                }
                else
                { // Queenside
                    return game->white_queenside_castle &&
                           game->board[7][1] == ' ' &&
                           game->board[7][2] == ' ' &&
                           game->board[7][3] == ' ' &&
                           !is_in_check(game, white);
                }
            }
            else
            {
                if (from.y != 0 || from.x != 4)
                    return false;
                if (dx > 0)
                { // Kingside
                    return game->black_kingside_castle &&
                           game->board[0][5] == ' ' &&
                           game->board[0][6] == ' ' &&
                           !is_in_check(game, white);
                }
                else
                { // Queenside
                    return game->black_queenside_castle &&
                           game->board[0][1] == ' ' &&
                           game->board[0][2] == ' ' &&
                           game->board[0][3] == ' ' &&
                           !is_in_check(game, white);
                }
            }
        }
        return false;
    }
    }
    return false;
}

void apply_move(ChessGame *game, Move move, SDL_Renderer *renderer, SDL_Texture *textures[12])
{
    if (game->game_over)
    {
        return; // Do not process further moves if the game is over.
    }

    // Validate the move
    if (!is_valid_move(game, move.from, move.to, true))
    {
        return;
    }

    // Create a temporary board to check if the move leaves the king in check
    ChessGame test_game = *game;
    char piece = test_game.board[move.from.y][move.from.x];
    test_game.board[move.to.y][move.to.x] = piece;
    test_game.board[move.from.y][move.from.x] = ' ';

    test_game.white_turn = !test_game.white_turn;
    if (is_in_check(&test_game, game->white_turn))
    {
        return;
    }

    // Apply the move on the real board
    piece = game->board[move.from.y][move.from.x];
    Position from = move.from;
    Position to = move.to;

    // En passant
    if (tolower(piece) == 'p' && to.x == game->en_passant.x && to.y == game->en_passant.y)
    {
        int dir = game->white_turn ? 1 : -1;
        game->board[to.y + dir][to.x] = ' ';
    }

    // Castling: move the rook accordingly
    if (tolower(piece) == 'k' && abs(from.x - to.x) == 2)
    {
        if (to.x == 6)
        { // Kingside
            game->board[to.y][5] = game->board[to.y][7];
            game->board[to.y][7] = ' ';
        }
        else
        { // Queenside
            game->board[to.y][3] = game->board[to.y][0];
            game->board[to.y][0] = ' ';
        }
    }

    // Update castling rights
    if (piece == 'K')
    {
        game->white_kingside_castle = game->white_queenside_castle = false;
    }
    else if (piece == 'k')
    {
        game->black_kingside_castle = game->black_queenside_castle = false;
    }
    else if (piece == 'R')
    {
        if (from.x == 0 && from.y == 7)
            game->white_queenside_castle = false;
        if (from.x == 7 && from.y == 7)
            game->white_kingside_castle = false;
    }
    else if (piece == 'r')
    {
        if (from.x == 0 && from.y == 0)
            game->black_queenside_castle = false;
        if (from.x == 7 && from.y == 0)
            game->black_kingside_castle = false;
    }

    // Update en passant target
    game->en_passant = (Position){-1, -1};
    if (tolower(piece) == 'p' && abs(from.y - to.y) == 2)
    {
        game->en_passant = (Position){from.x, (from.y + to.y) / 2};
    }

    // Handle promotion
    if (tolower(piece) == 'p' && (to.y == 0 || to.y == 7))
    {
        char promo = move.promotion;
        if (promo == ' ')
        {
            promo = get_promotion_choice(renderer, textures, game);
        }
        game->board[to.y][to.x] = game->white_turn ? toupper(promo) : tolower(promo);
    }
    else
    {
        game->board[to.y][to.x] = piece;
    }
    game->board[from.y][from.x] = ' ';

    // Switch turns
    game->white_turn = !game->white_turn;

    // Check for checkmate or stalemate
    bool has_legal_move = false;
    bool current_check = is_in_check(game, !game->white_turn);
    // Check if the player who just moved put opponent in check

    // Check all possible moves for current player (after turn switch)
    for (int y1 = 0; y1 < SIZE && !has_legal_move; y1++)
    {
        for (int x1 = 0; x1 < SIZE && !has_legal_move; x1++)
        {
            Position from_pos = {x1, y1};
            char p = game->board[y1][x1];
            if (p != ' ' && isupper(p) == game->white_turn)
            {
                for (int y2 = 0; y2 < SIZE && !has_legal_move; y2++)
                {
                    for (int x2 = 0; x2 < SIZE && !has_legal_move; x2++)
                    {
                        Position to_pos = {x2, y2};
                        if (is_valid_move(game, from_pos, to_pos, true))
                        {
                            // Test if this move would get us out of check
                            ChessGame test = *game;
                            test.board[to_pos.y][to_pos.x] = test.board[from_pos.y][from_pos.x];
                            test.board[from_pos.y][from_pos.x] = ' ';
                            test.white_turn = !test.white_turn; // Switch turns for check

                            if (!is_in_check(&test, game->white_turn))
                            {
                                has_legal_move = true;
                            }
                        }
                    }
                }
            }
        }
    }

    if (!has_legal_move)
    {
        game->game_over = true;
        // The player who just moved delivered checkmate, so they win
        game->winner = game->white_turn ? 'W' : 'B'; // Current player wins
        printf("CHECKMATE! %s wins!\n", game->winner == 'W' ? "Black" : "White");
    }
}


int main(int argc, char *argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return 1;
    }
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        printf("SDL_image could not initialize! SDL_image Error: %s\n", IMG_GetError());
        SDL_Quit();
        return 1;
    }
    
    SDL_Window *window = SDL_CreateWindow("Chess", 
                        SDL_WINDOWPOS_CENTERED, 
                        SDL_WINDOWPOS_CENTERED, 
                        WINDOW_WIDTH, 
                        WINDOW_HEIGHT, 
                        SDL_WINDOW_SHOWN);
    if (!window) {
        printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
        IMG_Quit();
        SDL_Quit();
        return 1;
    }
    
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        printf("Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return 1;
    }
    
    const char *piece_files[12] = {
        "pieces/wp.png", "pieces/wn.png", "pieces/wb.png", "pieces/wr.png", "pieces/wq.png", "pieces/wk.png",
        "pieces/bp.png", "pieces/bn.png", "pieces/bb.png", "pieces/br.png", "pieces/bq.png", "pieces/bk.png"
    };
    SDL_Texture *textures[12];
    for (int i = 0; i < 12; i++) {
        textures[i] = load_texture(renderer, piece_files[i]);
        if (!textures[i]) {
            printf("Failed to load texture for %s\n", piece_files[i]);
        }
    }

    //initialize game
    ChessGame game;
    initialize_board(&game);
    SDL_Event e;

    while (!game.game_over) {
        draw_board(renderer, textures, &game);
        
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                game.game_over = true;
            }
            if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
                int x = e.button.x / TILE_SIZE;
                int y = e.button.y / TILE_SIZE;
                Position clicked = {x, y};
                
                if (game.selected.x == -1) {
                    // Select a piece
                    char p = game.board[y][x];
                    if (p != ' ' && isupper(p) == game.white_turn) {
                        game.selected = clicked;
                    }
                } else {
                    // Try to move the selected piece
                    if (is_valid_move(&game, game.selected, clicked, true)) {
                        char promo = ' ';
                        if (tolower(game.board[game.selected.y][game.selected.x]) == 'p' && 
                            (clicked.y == 0 || clicked.y == 7)) {
                            promo = ' ';
                        }
                        apply_move(&game, (Move){game.selected, clicked, promo}, renderer, textures);
                    }
                    game.selected = (Position){-1, -1};
                }
            }
            // Toggle move suggestions with 'H' key
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_h) {
                game.show_suggestions = !game.show_suggestions;
            }
        }
    }

    // Game over: display final board for a few seconds
    draw_board(renderer, textures, &game);
    SDL_Delay(3000);

    // Cleanup
    for (int i = 0; i < 12; i++) {
        if (textures[i]) {
            SDL_DestroyTexture(textures[i]);
        }
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    IMG_Quit();
    SDL_Quit();
    return 0;
}   