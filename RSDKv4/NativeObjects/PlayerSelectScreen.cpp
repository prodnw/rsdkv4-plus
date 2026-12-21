#include "RetroEngine.hpp"

void PlayerSelectScreen_Create(void *objPtr)
{
    RSDK_THIS(PlayerSelectScreen);
    self->labelPtr                  = CREATE_ENTITY(TextLabel);
    self->labelPtr->useRenderMatrix = true;
    self->labelPtr->fontID          = FONT_HEADING;
    self->labelPtr->scale           = 0.2;
    self->labelPtr->alpha           = 256;
    self->labelPtr->x               = -144.0;
    self->labelPtr->y               = 100.0;
    self->labelPtr->z               = 16.0;
    self->labelPtr->state           = TEXTLABEL_STATE_IDLE;
    SetStringToFont(self->labelPtr->text, strPlayerSelect, FONT_HEADING);
    
    // Sonic
    {
        if (playerCount >= 3)
            self->sonicX = -88.0;
        else if (playerCount >= 2)
            self->sonicX = -60.0;
        else
            self->sonicX = 0.0;
        
        if (playerCount >= 3)
            self->sonicY = 28.0;
        else
            self->sonicY = 0.0;
        
        SetStringToFont(self->textSonic, strSonic, FONT_TEXT);
        self->sonicTextX = GetTextWidth(self->textSonic, FONT_TEXT, 0.2) * -0.5;
    }
    
    // Tails
    {
        if (playerCount >= 3)
            self->tailsX = 0.0;
        else
            self->tailsX = 60.0;
        
        if (playerCount >= 3)
            self->tailsY = -12.0;
        else
            self->tailsY = 0.0;
        
        SetStringToFont(self->textTails, strTails, FONT_TEXT);
        self->tailsTextX = GetTextWidth(self->textTails, FONT_TEXT, 0.2) * -0.5;
    }
    
    // Knuckles
    {
        self->knuxX = 88.0;
        self->knuxY = 28.0;
        
        SetStringToFont(self->textKnux, strKnuckles, FONT_TEXT);
        self->knuxTextX = GetTextWidth(self->textKnux, FONT_TEXT, 0.2) * -0.5;
    }
    
    // funny bug
    if (Engine.gameType == GAME_SONICCD)
        self->tailsTextX = self->knuxTextX;
    
    self->meshPanel = LoadMesh("Data/Game/Models/Panel.bin", 255);
    SetMeshVertexColors(self->meshPanel, 0, 0, 0, 0xC0);
    
    self->textureArrows    = LoadTexture("Data/Game/Menu/ArrowButtons.png", TEXFMT_RGBA4444);
    self->texturePlayerSel = LoadTexture("Data/Game/Menu/PlayerSelect.png", TEXFMT_RGBA8888);
    self->backPressed      = false;
    self->flag             = true;
}
void PlayerSelectScreen_Main(void *objPtr)
{
    RSDK_THIS(PlayerSelectScreen);

    NativeEntity_SaveSelect *saveSel = self->saveSel;
    NativeEntity_TextLabel *label    = self->labelPtr;
    SaveGame *saveGame               = (SaveGame *)saveRAM;

    switch (self->state) {
        case PLAYERSELECTSCREEN_STATE_ENTER:
            if (self->alpha < 0x100)
                self->alpha += 8;

            self->scale += ((1.025 - self->scale) / ((60.0 * Engine.deltaTime) * 8.0));
            if (self->scale < -8.0)
                self->scale = -8.0;

            NewRenderState();
            MatrixScaleXYZF(&self->matrix1, self->scale, self->scale, 1.0);
            MatrixTranslateXYZF(&self->matrixTemp, 0.0, -8.0, 160.0);
            MatrixMultiplyF(&self->matrix1, &self->matrixTemp);
            SetRenderMatrix(&self->matrix1);
            label->renderMatrix = self->matrix1;

            self->timer += Engine.deltaTime;
            if (self->timer > 0.5) {
                self->timer      = 0.0;
                self->state      = PLAYERSELECTSCREEN_STATE_MAIN;
                keyPress[0].start = false;
                keyPress[0].A     = false;
                self->alpha      = 256;
                if (usePhysicalControls)
                    self->playerID = SAVESEL_SONIC;
            }
            break;

        case PLAYERSELECTSCREEN_STATE_MAIN:
            CheckKeyDown(keyDown);
            CheckKeyPress(keyPress);
            SetRenderMatrix(&self->matrixTemp);
            if (usePhysicalControls) {
                if (touches > 0) {
                    usePhysicalControls = false;
                }
                else {
                    if (keyPress[0].left) {
                        --self->playerID;
                        
                        // Skip Sonic & Tails in CD18
                        if (self->playerID == SAVESEL_ST && !(playerCount >= 4))
                            --self->playerID;
                        
                        if (saveGame->knuxUnlocked && (playerCount >= 3)) {
                            PlaySfxByName("Menu Move", false);
                            PlaySfxByName("Menu Button", false);
                            if (self->playerID < SAVESEL_SONIC)
                                self->playerID = SAVESEL_KNUX;
                        }
                        else if (saveGame->tailsUnlocked && (playerCount >= 2)) {
                            PlaySfxByName("Menu Move", false);
                            PlaySfxByName("Menu Button", false);
                            if (self->playerID < SAVESEL_SONIC)
                                self->playerID = SAVESEL_TAILS;
                        }
                        else {
                            self->playerID = SAVESEL_SONIC;
                        }
                    }
                    else if (keyPress[0].right) {
                        ++self->playerID;
                        
                        // Skip Sonic & Tails in CD18
                        if (self->playerID == SAVESEL_ST && !(playerCount >= 4))
                            ++self->playerID;
                        
                        if (saveGame->knuxUnlocked && (playerCount >= 3)) {
                            PlaySfxByName("Menu Move", false);
                            PlaySfxByName("Menu Button", false);

                            if (self->playerID > SAVESEL_KNUX)
                                self->playerID = SAVESEL_SONIC;
                        }
                        else if (saveGame->tailsUnlocked && (playerCount >= 2)) {
                            PlaySfxByName("Menu Move", false);
                            PlaySfxByName("Menu Button", false);

                            if (self->playerID > SAVESEL_TAILS)
                                self->playerID = SAVESEL_SONIC;
                        }
                        else {
                            self->playerID = SAVESEL_SONIC;
                        }
                    }
                    if (keyPress[0].start || keyPress[0].A) {
                        PlaySfxByName("Menu Select", false);
                        PlaySfxByName("Select", false);
                        StopMusic(true);
                        self->state = PLAYERSELECTSCREEN_STATE_ACTION;
                    }
                    else if (keyPress[0].B) {
                        PlaySfxByName("Menu Back", false);
                        self->backPressed = false;
                        self->state       = PLAYERSELECTSCREEN_STATE_EXIT;
                    }
                }
            }
            else {
                if (touches > 0) {
                    if (CheckTouchRect(self->sonicX, self->sonicY, 40.0, 40.0) < 0) {
                        if (self->playerID == SAVESEL_SONIC)
                            self->playerID = SAVESEL_NONE;
                    }
                    else {
                        self->playerID = SAVESEL_SONIC;
                    }
                    if (saveGame->tailsUnlocked && (playerCount >= 2)) {
                        if (playerCount >= 4) {
                            if (CheckTouchRect(-84.0, -64.0, 16.0, 16.0) < 0) {
                                if (self->playerID == SAVESEL_ST)
                                    self->playerID = SAVESEL_SONIC;
                            }
                            else {
                                self->playerID = SAVESEL_ST;
                            }
                        }
                        if (CheckTouchRect(self->tailsX, self->tailsY, 40.0, 40.0) < 0) {
                            if (self->playerID == SAVESEL_TAILS)
                                self->playerID = SAVESEL_NONE;
                        }
                        else {
                            self->playerID = SAVESEL_TAILS;
                        }
                    }
                    if (saveGame->knuxUnlocked && (playerCount >= 3)) {
                        if (CheckTouchRect(self->knuxX, self->knuxY, 40.0, 40.0) < 0) {
                            if (self->playerID == SAVESEL_KNUX)
                                self->playerID = SAVESEL_NONE;
                        }
                        else {
                            self->playerID = SAVESEL_KNUX;
                        }
                    }
                    self->backPressed = CheckTouchRect(128.0, -92.0, 32.0, 32.0) >= 0;
                    if (self->state == PLAYERSELECTSCREEN_STATE_MAIN && (keyDown[0].left || keyDown[0].right)) {
                        usePhysicalControls = true;
                        self->playerID      = SAVESEL_SONIC;
                    }
                }
                else {
                    if (self->playerID > 0) {
                        PlaySfxByName("Menu Select", false);
                        PlaySfxByName("Select", false);
                        StopMusic(true);
                        self->state = PLAYERSELECTSCREEN_STATE_ACTION;
                    }
                    if (self->backPressed || keyPress[0].B) {
                        PlaySfxByName("Menu Back", false);
                        self->backPressed = false;
                        self->state       = PLAYERSELECTSCREEN_STATE_EXIT;
                    }
                    else if (self->state == PLAYERSELECTSCREEN_STATE_MAIN && (keyDown[0].left || keyDown[0].right)) {
                        usePhysicalControls = true;
                        self->playerID      = SAVESEL_SONIC;
                    }
                }
            }
            break;

        case PLAYERSELECTSCREEN_STATE_ACTION:
            SetRenderMatrix(&self->matrixTemp);

            self->timer2 += Engine.deltaTime;
            self->timer += Engine.deltaTime;
            if (self->timer2 > 0.1) {
                self->timer2 -= 0.1;
            }
            self->flag = self->timer2 > 0.05;

            if (self->timer > 1.0) {
                self->flag  = true;
                self->timer = 0.0;
                self->state = PLAYERSELECTSCREEN_STATE_IDLE;
                if (saveSel->selectedButton <= 0) {
                    SetGlobalVariableByName("options.saveSlot", 0);
                    SetGlobalVariableByName("options.gameMode", 0);
                }
                else {
                    SetGlobalVariableByName("options.saveSlot", saveSel->selectedButton - 1);
                    SetGlobalVariableByName("options.gameMode", 1);

                    switch (self->playerID) {
                        case SAVESEL_SONIC: saveGame->files[saveSel->selectedButton - 1].characterID = 0; break;
                        case SAVESEL_TAILS: saveGame->files[saveSel->selectedButton - 1].characterID = 1; break;
                        case SAVESEL_KNUX: saveGame->files[saveSel->selectedButton - 1].characterID = 2; break;
                        case SAVESEL_ST: saveGame->files[saveSel->selectedButton - 1].characterID = 3; break;
                    }

                    saveGame->files[saveSel->selectedButton - 1].lives          = 3;
                    saveGame->files[saveSel->selectedButton - 1].score          = 0;
                    saveGame->files[saveSel->selectedButton - 1].scoreBonus     = 50000;
                    saveGame->files[saveSel->selectedButton - 1].stageID        = 1;
                    saveGame->files[saveSel->selectedButton - 1].emeralds       = 0;
                    saveGame->files[saveSel->selectedButton - 1].specialStageID = 0;
                    WriteSaveRAMData();
                }
                SetGlobalVariableByName("options.stageSelectFlag", 0);
                SetGlobalVariableByName("player.lives", 3);
                SetGlobalVariableByName("player.score", 0);
                SetGlobalVariableByName("player.scoreBonus", 50000);
                SetGlobalVariableByName("specialStage.listPos", 0);
                SetGlobalVariableByName("specialStage.emeralds", 0);
                SetGlobalVariableByName("specialStage.nextZone", 0);
                SetGlobalVariableByName("timeAttack.result", 0);
                SetGlobalVariableByName("lampPostID", 0);
                SetGlobalVariableByName("starPostID", 0);
                debugMode = false;

                int charID = 0;
                switch (self->playerID) {
                    case SAVESEL_SONIC: charID = 0; break;
                    case SAVESEL_TAILS: charID = 1; break;
                    case SAVESEL_KNUX: charID = 2; break;
                    case SAVESEL_ST: charID = 3; break;
                }
                InitStartingStage(STAGELIST_PRESENTATION, 0, charID);

                CREATE_ENTITY(FadeScreen);
            }
            break;

        case PLAYERSELECTSCREEN_STATE_IDLE: SetRenderMatrix(&self->matrixTemp); break;

        case PLAYERSELECTSCREEN_STATE_EXIT:
            if (self->alpha > 0)
                self->alpha -= 8;

            if (self->timer >= 0.2)
                self->scale += ((-1.0f - self->scale) / ((60.0 * Engine.deltaTime) * 8.0));
            else
                self->scale += ((1.5 - self->scale) / ((60.0 * Engine.deltaTime) * 8.0));
            if (self->scale < 0.0)
                self->scale = 0.0;

            NewRenderState();
            MatrixScaleXYZF(&self->matrix1, self->scale, self->scale, 1.0);
            MatrixTranslateXYZF(&self->matrixTemp, 0.0, -8.0, 160.0);
            MatrixMultiplyF(&self->matrix1, &self->matrixTemp);
            SetRenderMatrix(&self->matrix1);
            label->renderMatrix = self->matrix1;

            self->timer += Engine.deltaTime;
            if (self->timer > 0.5) {
                saveSel->state = SAVESELECT_STATE_EXITSUBMENU;
                RemoveNativeObject(label);
                RemoveNativeObject(self);
                return;
            }
            break;

        default: break;
    }
    
    
    // Sonic
    {
        // BG Circle
        RenderMesh(self->meshPanel, MESH_COLORS, false);
        if ((self->playerID == SAVESEL_SONIC || self->playerID == SAVESEL_ST) && self->flag) {
            SetRenderVertexColor(255, 192, 0);
            
            // Scale it up slightly if selected without touch controls
            if (self->playerID == SAVESEL_SONIC && usePhysicalControls) {
                RenderImage(self->sonicX, self->sonicY, 8.0, 0.325, 0.325, 128.0, 128.0, 256.0, 256.0, 256.0, 256.0, 255, self->texturePlayerSel);
            }
            else {
                RenderImage(self->sonicX, self->sonicY, 8.0, 0.3, 0.3, 128.0, 128.0, 256.0, 256.0, 256.0, 256.0, 255, self->texturePlayerSel);
            }
        }
        else {
            SetRenderVertexColor(255, 255, 0);
            RenderImage(self->sonicX, self->sonicY, 8.0, 0.3, 0.3, 128.0, 128.0, 256.0, 256.0, 256.0, 256.0, 255, self->texturePlayerSel);
        }
        
        // Character Image
        SetRenderVertexColor(255, 255, 255);
        RenderImage(self->sonicX, self->sonicY + 4.0, 8.0, 0.3, 0.3, 128.0, 128.0, 256.0, 256.0, 0.0, 0.0, 255, self->texturePlayerSel);
        
        // Text
        if ((self->playerID == SAVESEL_SONIC || self->playerID == SAVESEL_ST) && self->flag)
            SetRenderVertexColor(0xFF, 0xFF, 0x40);
        else
            SetRenderVertexColor(0xFF, 0xFF, 0xFF);
        RenderText(self->textSonic, FONT_TEXT, self->sonicX + self->sonicTextX, self->sonicY - 52.0, 8.0, 0.2, 255);
    }
    
    
    // Tails
    if (playerCount >= 2) {
        // BG Circle
        if ((self->playerID == SAVESEL_TAILS || self->playerID == SAVESEL_ST) && self->flag) {
            SetRenderVertexColor(0, 96, 0xFF);
        }
        else {
            SetRenderVertexColor(0, 0x80, 0xFF);
            RenderImage(self->tailsX, self->tailsY, 8.0, 0.3, 0.3, 128.0, 128.0, 256.0, 256.0, 256.0, 256.0, 255, self->texturePlayerSel);
        }
        if (self->playerID == SAVESEL_TAILS && usePhysicalControls) {
            RenderImage(self->tailsX, self->tailsY, 8.0, 0.325, 0.325, 128.0, 128.0, 256.0, 256.0, 256.0, 256.0, 0xFF, self->texturePlayerSel);
        }
        else {
            RenderImage(self->tailsX, self->tailsY, 8.0, 0.3, 0.3, 128.0, 128.0, 256.0, 256.0, 256.0, 256.0, 0xFF, self->texturePlayerSel);
        }
        
        // Character Image
        if (saveGame->tailsUnlocked)
            SetRenderVertexColor(255, 255, 255);
        else
            SetRenderVertexColor(0, 0, 0);
        RenderImage(self->tailsX, self->tailsY + 4.0, 8.0, 0.3, 0.3, 128.0, 128.0, 256.0, 256.0, 256.0, 0.0, 255, self->texturePlayerSel);
        
        // Text
        if (saveGame->tailsUnlocked && (playerCount >= 2)) {
            if ((self->playerID == SAVESEL_TAILS || self->playerID == SAVESEL_ST) && self->flag)
                SetRenderVertexColor(0xFF, 0xFF, 0x40);
            else
                SetRenderVertexColor(0xFF, 0xFF, 0xFF);
        }
        else {
            SetRenderVertexColor(0xA0, 0xA0, 0xA0);
        }
        RenderText(self->textTails, FONT_TEXT, self->tailsX + self->tailsTextX, self->tailsY - 52.0, 8.0, 0.2, 0xFF);
    }
    
    
    // Knuckles
    if (playerCount >= 3) {
        // BG Circle
        if (self->playerID == SAVESEL_KNUX && self->flag) {
            SetRenderVertexColor(0, 128, 0);
            if (usePhysicalControls) {
                RenderImage(self->knuxX, self->knuxY, 8.0, 0.325, 0.325, 128.0, 128.0, 256.0, 256.0, 256.0, 256.0, 0xFF, self->texturePlayerSel);
            }
            else {
                RenderImage(self->knuxX, self->knuxY, 8.0, 0.3, 0.3, 128.0, 128.0, 256.0, 256.0, 256.0, 256.0, 0xFF, self->texturePlayerSel);
            }
        }
        else {
            SetRenderVertexColor(0, 144, 0);
            RenderImage(self->knuxX, self->knuxY, 8.0, 0.3, 0.3, 128.0, 128.0, 256.0, 256.0, 256.0, 256.0, 0xFF, self->texturePlayerSel);
        }
        
        // Character Image
        if (saveGame->knuxUnlocked)
            SetRenderVertexColor(0xFF, 0xFF, 0xFF);
        else
            SetRenderVertexColor(0, 0, 0);
        RenderImage(self->knuxX, self->knuxY + 4.0, 8.0, 0.3, 0.3, 128.0, 128.0, 256.0, 256.0, 0.0, 256.0, 0xFF, self->texturePlayerSel);
        
        // Text
        if (saveGame->knuxUnlocked && (playerCount >= 3)) {
            if (self->playerID == SAVESEL_KNUX && self->flag)
                SetRenderVertexColor(0xFF, 0xFF, 0x40);
            else
                SetRenderVertexColor(0xFF, 0xFF, 0xFF);
        }
        else {
            SetRenderVertexColor(0xA0, 0xA0, 0xA0);
        }
        RenderText(self->textKnux, FONT_TEXT, self->knuxX + self->knuxTextX, self->knuxY - 50.0, 8.0, 0.2, 0xFF);
    }
    
    
    // Sonic & Tails
    if (saveGame->tailsUnlocked && (playerCount >= 4)) {
        if (self->playerID == SAVESEL_ST && self->flag) {
            SetRenderVertexColor(255, 64, 0);
            RenderImage(-88.0, -60.0, 8.0, 0.135, 0.135, 128.0, 128.0, 256.0, 256.0, 256.0, 256.0, 0xFF, self->texturePlayerSel);
            RenderRect(-96.0, -58.0, 8.0, 16.0, 4.0, 0xFF, 0xFF, 0x40, 0xFF);
            RenderRect(-90.0, -52.0, 8.0, 4.0, 16.0, 0xFF, 0xFF, 0x40, 0xFF);
            RenderRect(-36.0, -58.0, 8.0, 10.0, 4.0, 0xFF, 0xFF, 0x40, 0xFF);
            RenderRect(-52.0, -58.0, 8.0, 10.0, 4.0, 0xFF, 0xFF, 0x40, 0xFF);
            RenderRect(-68.0, -58.0, 8.0, 10.0, 4.0, 0xFF, 0xFF, 0x40, 0xFF);
            RenderRect(-90.0, -30.0, 8.0, 4.0, 10.0, 0xFF, 0xFF, 0x40, 0xFF);
        }
        else {
            SetRenderVertexColor(255, 0, 0);
            RenderImage(-88.0, -60.0, 8.0, 0.125, 0.125, 128.0, 128.0, 256.0, 256.0, 256.0, 256.0, 0xFF, self->texturePlayerSel);
            RenderRect(-96.0, -58.0, 8.0, 16.0, 4.0, 0xFF, 0xFF, 0xFF, 0xFF);
            RenderRect(-90.0, -52.0, 8.0, 4.0, 16.0, 0xFF, 0xFF, 0xFF, 0xFF);
            RenderRect(-36.0, -58.0, 8.0, 10.0, 4.0, 0xFF, 0xFF, 0xFF, 0xFF);
            RenderRect(-52.0, -58.0, 8.0, 10.0, 4.0, 0xFF, 0xFF, 0xFF, 0xFF);
            RenderRect(-68.0, -58.0, 8.0, 10.0, 4.0, 0xFF, 0xFF, 0xFF, 0xFF);
            RenderRect(-90.0, -30.0, 8.0, 4.0, 10.0, 0xFF, 0xFF, 0xFF, 0xFF);
        }
    }
    
    
    NewRenderState();
    SetRenderMatrix(NULL);
    
    
    // Back button
    SetRenderVertexColor(0xFF, 0xFF, 0xFF);
    if (self->backPressed)
        RenderImage(128.0, -92.0, 160.0, 0.3, 0.3, 64.0, 64.0, 128.0, 128.0, 128.0, 128.0, self->alpha, self->textureArrows);
    else
        RenderImage(128.0, -92.0, 160.0, 0.3, 0.3, 64.0, 64.0, 128.0, 128.0, 128.0, 0.0, self->alpha, self->textureArrows);
}
