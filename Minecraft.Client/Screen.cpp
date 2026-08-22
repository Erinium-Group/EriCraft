#include "stdafx.h"
#include "Screen.h"
#include "Button.h"
#include "GuiParticles.h"
#include "Tesselator.h"
#include "Textures.h"
#include "..\Minecraft.World\SoundTypes.h"
#ifdef _WINDOWS64
#include "Windows64\MenuInput.h"
#endif



Screen::Screen()	// 4J added
{
	minecraft = NULL;
	width = 0;
    height = 0;
	passEvents = false;
	font = NULL;
	particles = NULL;
	clickedButton = NULL;
}

void Screen::render(int xm, int ym, float a)
{
	AUTO_VAR(itEnd, buttons.end());
	for (AUTO_VAR(it, buttons.begin()); it != itEnd; it++)
	{
        Button *button = *it; //buttons[i];
        button->render(minecraft, xm, ym);
    }
}

void Screen::keyPressed(wchar_t eventCharacter, int eventKey)
{
	if (eventKey == Keyboard::KEY_ESCAPE)
	{
		minecraft->setScreen(NULL);
//    minecraft->grabMouse();	// 4J - removed
	}
}

wstring Screen::getClipboard()
{
	// 4J - removed
	return NULL;
}

void Screen::setClipboard(const wstring& str)
{
	// 4J - removed
}

void Screen::mouseClicked(int x, int y, int buttonNum)
{
    if (buttonNum == 0)
	{
		AUTO_VAR(itEnd, buttons.end());
		for (AUTO_VAR(it, buttons.begin()); it != itEnd; it++)
		{
            Button *button = *it; //buttons[i];
            if (button->clicked(minecraft, x, y))
			{
                clickedButton = button;
                minecraft->soundEngine->playUI(eSoundType_RANDOM_CLICK, 1, 1);
                buttonClicked(button);
            }
        }
    }
}

void Screen::mouseReleased(int x, int y, int buttonNum)
{
    if (clickedButton!=NULL && buttonNum==0)
	{
        clickedButton->released(x, y);
        clickedButton = NULL;
    }
}

void Screen::buttonClicked(Button *button)
{
}

void Screen::init(Minecraft *minecraft, int width, int height)
{
    particles = new GuiParticles(minecraft);
    this->minecraft = minecraft;
    this->font = minecraft->font;
    this->width = width;
    this->height = height;
    buttons.clear();
    init();
}

void Screen::setSize(int width, int height)
{
    this->width = width;
    this->height = height;
}

void Screen::init()
{
}

void Screen::updateEvents()
{
#ifdef _WINDOWS64
    while (MenuInput::HasMouseEvent()) {
        mouseEvent();
    }
    while (MenuInput::HasKeyEvent()) {
        keyboardEvent();
    }
#endif
}

void Screen::mouseEvent()
{
#ifdef _WINDOWS64
    MouseEvent evt = MenuInput::PopMouseEvent();
    // Convert window client pixel coords to GUI logical coords
    // Use actual window client area dimensions (from MenuInput), not width_phys (hardcoded 1280)
    int clientW = MenuInput::GetClientWidth();
    int clientH = MenuInput::GetClientHeight();
    int xm = evt.x * width / clientW;
    int ym = evt.y * height / clientH;
    if (evt.down) {
        mouseClicked(xm, ym, evt.button);
    } else {
        mouseReleased(xm, ym, evt.button);
    }
#endif
}

void Screen::keyboardEvent()
{
#ifdef _WINDOWS64
    KeyEvent evt = MenuInput::PopKeyEvent();
    if (evt.down) {
        // Convert Win32 VK code to Keyboard::KEY_* constant
        int mappedKey = -1;

        // Letters A-Z: VK 0x41-0x5A → KEY_A(0) - KEY_Z(25)
        if (evt.vkCode >= 0x41 && evt.vkCode <= 0x5A)
            mappedKey = evt.vkCode - 0x41;
        else switch (evt.vkCode)
        {
        case VK_SPACE:   mappedKey = Keyboard::KEY_SPACE;  break;
        case VK_LSHIFT:  mappedKey = Keyboard::KEY_LSHIFT; break;
        case VK_ESCAPE:  mappedKey = Keyboard::KEY_ESCAPE; break;
        case VK_BACK:    mappedKey = Keyboard::KEY_BACK;   break;
        case VK_RETURN:  mappedKey = Keyboard::KEY_RETURN; break;
        case VK_RSHIFT:  mappedKey = Keyboard::KEY_RSHIFT; break;
        case VK_UP:      mappedKey = Keyboard::KEY_UP;     break;
        case VK_DOWN:    mappedKey = Keyboard::KEY_DOWN;    break;
        case VK_TAB:     mappedKey = Keyboard::KEY_TAB;    break;
        }

        if (mappedKey >= 0) {
            keyPressed(evt.character, mappedKey);
        } else if (evt.character != 0) {
            keyPressed(evt.character, -1);
        }
    }
#endif
}

void Screen::tick()
{
}

void Screen::removed()
{
}

void Screen::renderBackground()
{
	renderBackground(0);
}

void Screen::renderBackground(int vo)
{
	if (minecraft->level != NULL)
	{
		fillGradient(0, 0, width, height, 0xc0101010, 0xd0101010);
	}
	else
	{
		renderDirtBackground(vo);
	}
}

void Screen::renderDirtBackground(int vo)
{
    glDisable(GL_FOG);
    Tesselator *t = Tesselator::getInstance();
    glBindTexture(GL_TEXTURE_2D, minecraft->textures->loadTexture(TN_GUI_GUI, L"gui/background.png"));
    glColor4f(1, 1, 1, 1);
    float s = 32;
    t->begin();
    t->color(0x404040);
    t->vertexUV((float)(0), (float)(height), 0.0f, 0.0f, (float)(height / s + vo));
    t->vertexUV((float)(width), (float)(height), 0.0f, (float)(width / s), (float)(height / s + vo));
    t->vertexUV((float)(width), (float)(0), 0.0f, (float)(width / s), (float)(0 + vo));
    t->vertexUV((float)(0), (float)(0), 0.0f, 0.0f, (float)(0 + vo));
    t->end();
}

bool Screen::isPauseScreen()
{
	return true;
}

void Screen::confirmResult(bool result, int id)
{
}

void Screen::tabPressed()
{
}
