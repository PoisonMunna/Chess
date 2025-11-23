cd /d/coding/c/chess (file location)

Compiling code 
gcc chess.c -o chess.exe $(sdl2-config --cflags --libs) -lSDL2_image

Running Code
./chess.exe


PROJECT NAME 
# Chess Engine (C + SDL2)

##  Key Features
   **Comprehensive Move Logic:**
       Validates movement geometry for **Pawn, Rook, Knight, Bishop, Queen, and King**.
       Calculates standard captures and non-capturing moves.
       **En Passant:** Tracks ephemeral target squares to allow special pawn captures.
       **Castling:** Verifies castling rights based on King/Rook movement history and board occupancy.
       **Promotion:** Features a graphical sub-menu to handle Pawn promotion at the 1st and 8th ranks.
   **Advanced Game State Management:**
       **Turn Enforcement:** Strictly alternates control between White and Black.
    *   **Check Constraints:** Prevents any move that leaves the player's King exposed to attack.
       **Pinned Piece Handling:** Logic prevents moving a piece if it is the only thing blocking a check on the King.
       **Win/Loss/Draw Detection:**
           **Checkmate:** Detects when a player has zero legal moves while in check.
           **Stalemate:** Detects when a player has zero legal moves while *not* in check (Draw).

##  Graphics & UI
   **Procedural Rendering:**
       Draws the chessboard grid programmatically (no static background image), allowing for easy color customization.
       Uses **Alpha Blending** for transparent PNG piece textures.
   **Visual Feedback System:**
       **Selection Highlight:** Highlights the currently selected piece in Orange.
       **Legal Move Overlay:** Dynamically calculates and renders Green highlights on valid destination squares.
       **Last Move Tracking:** Updates board state instantly upon valid input.
   **Asset Management:**
       Dynamically loads 12 unique piece textures at runtime using `SDL_image`.

## Technical Advantages
   **Simulation-Based Validation:**
       Uses a "look-ahead" strategy: Creates a temporary copy of the board (`test_game`) to simulate a move and verify safety before committing it to the actual game state.
   **Efficient Event Loop:**
       Utilizes `SDL_PollEvent` for non-blocking input handling, keeping the window responsive at 60+ FPS.
       Supports Keyboard inputs (Arrow keys/Enter) and Mouse inputs simultaneously.
   **Memory Management:**
       Implements proper initialization and destruction of SDL Textures, Renderers, and Windows to prevent memory leaks.
   **Struct-Based Design:**
       Encapsulates game state (Board, Flags, Turn, Selection) into a single `ChessGame` structure, making the code modular and easy to save/load in the future.

##  Inputs & Controls
   **Mouse Interaction:**
       **Left Click:** Select Piece / Move Piece.
       **Click-to-Move:** Intuitive "Source -> Destination" control scheme.
   **Keyboard Shortcuts:**
       **'H' Key:** Toggle "Hint Mode" (Shows/Hides valid move suggestions).
       **Arrow Keys:** Navigate the Pawn Promotion selection menu.
       **Enter:** Confirm Pawn Promotion selection.

## Development Scope
   **No External Game Engine:** Built entirely from scratch in C, demonstrating raw logic implementation without reliance on Unity, Unreal, or Godot.
   **Cross-Platform:** Compatible with Windows, Linux, and macOS (provided SDL2 libraries are present).