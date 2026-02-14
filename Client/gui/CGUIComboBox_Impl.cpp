/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        gui/CGUIComboBox_Impl.h
 *  PURPOSE:     Combobox widget class
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"

#define CGUICOMBOBOX_NAME "CGUI/Combobox"

CGUIComboBox_Impl::CGUIComboBox_Impl(CGUIElement* pParent, const char* szCaption)
{
    // Get an unique identifier for CEGUI (gah, there's gotta be an another way)
    char szUnique[CGUI_CHAR_SIZE];
    g_pGUI->GetUniqueName(szUnique);

    // Create the window and set default settings
    m_pWindow = g_pGUI->GetWindowManager()->createWindow(CGUICOMBOBOX_NAME, szUnique);
    m_pWindow->setDestroyedByParent(false);

    // This needs a better alternative, so changing comboBox will change this - Jyrno42
    storedCaption = CGUI_Impl::GetUTFString(szCaption);

    m_pWindow->setText(storedCaption);

    m_pWindow->setSize(CEGUI::Absolute, CEGUI::Size(128.0f, 24.0f));
    m_pWindow->setVisible(true);

    // Store the pointer to this CGUI element in the CEGUI element
    m_pWindow->setUserData(reinterpret_cast<void*>(this));

    // Add out changed event
    m_pWindow->subscribeEvent(CEGUI::Combobox::EventListSelectionAccepted, CEGUI::Event::Subscriber(&CGUIComboBox_Impl::Event_OnSelectionAccepted, this));
    m_pWindow->subscribeEvent(CEGUI::Combobox::EventDropListRemoved, CEGUI::Event::Subscriber(&CGUIComboBox_Impl::Event_OnDropListRemoved, this));

    AddEvents();

    // If a parent is specified, add it to it's children list, if not, add it as a child to the pManager
    if (pParent)
    {
        SetParent(pParent);
    }
    else
    {
        g_pGUI->AddChild(this);
        SetParent(nullptr);
    }
}

CGUIComboBox_Impl::~CGUIComboBox_Impl()
{
    Clear();
    DestroyElement();
}

CGUIListItem* CGUIComboBox_Impl::AddItem(const char* szText)
{
    CGUIListItem_Impl*  pNewItem = new CGUIListItem_Impl(szText, CGUIListItem_Impl::TextItem, NULL);
    CEGUI::ListboxItem* pListboxItem = pNewItem->GetListItem();
    reinterpret_cast<CEGUI::Combobox*>(m_pWindow)->addItem(pListboxItem);
    m_Items[pNewItem->GetListItem()] = pNewItem;
    return pNewItem;
}

CGUIListItem* CGUIComboBox_Impl::AddItem(CGUIStaticImage* pImage)
{
    CGUIListItem_Impl*  pNewItem = new CGUIListItem_Impl("", CGUIListItem_Impl::ImageItem, (CGUIStaticImage_Impl*)pImage);
    CEGUI::ListboxItem* pListboxItem = pNewItem->GetListItem();
    reinterpret_cast<CEGUI::Combobox*>(m_pWindow)->addItem(pListboxItem);
    m_Items[pNewItem->GetListItem()] = pNewItem;
    return pNewItem;
}
bool CGUIComboBox_Impl::RemoveItem(int index)
{
    auto* pCombo = reinterpret_cast<CEGUI::Combobox*>(m_pWindow);
    if (!pCombo)
        return false;

    int count = (int)pCombo->getItemCount();
    if (index < 0 || index >= count)
        return false;

    CEGUI::ListboxItem* pItem = pCombo->getListboxItemFromIndex(index);
    if (!pItem)
        return false;

    // убрать из списка
    pCombo->removeItem(pItem);

    // убрать из map + удалить обёртку (она удалит m_pListItem)
    auto it = m_Items.find(pItem);
    if (it != m_Items.end())
    {
        delete it->second;
        m_Items.erase(it);
    }

    return true;
}



CGUIListItem* CGUIComboBox_Impl::GetSelectedItem()
{
    return GetListItem(reinterpret_cast<CEGUI::Combobox*>(m_pWindow)->getSelectedItem());
}

int CGUIComboBox_Impl::GetSelectedItemIndex()
{
    CEGUI::ListboxItem*                                             pItem = reinterpret_cast<CEGUI::Combobox*>(m_pWindow)->getSelectedItem();
    CFastHashMap<CEGUI::ListboxItem*, CGUIListItem_Impl*>::iterator it;
    it = m_Items.find(pItem);
    if (it == m_Items.end())
        return -1;

    try
    {
        return reinterpret_cast<CEGUI::Combobox*>(m_pWindow)->getItemIndex(it->first);
    }
    catch (...)
    {
        return -1;
    }
}

int CGUIComboBox_Impl::GetItemIndex(CGUIListItem* pItem)
{
    CFastHashMap<CEGUI::ListboxItem*, CGUIListItem_Impl*>::iterator it;
    bool                                                            found;

    for (it = m_Items.begin(); it != m_Items.end(); it++)
    {
        if (it->second == pItem)
        {
            found = true;
            break;
        }
    }
    if (found)
    {
        try
        {
            return reinterpret_cast<CEGUI::Combobox*>(m_pWindow)->getItemIndex(it->first);
        }
        catch (...)
        {
            return -1;
        }
    }

    return -1;
}

const char* CGUIComboBox_Impl::GetItemText(int index)
{
    static std::string s_Return;

    auto* pCombo = reinterpret_cast<CEGUI::Combobox*>(m_pWindow);
    if (!pCombo)
        return "";

    // -1 значит текущий текст в editbox
    if (index == -1)
    {
        s_Return = pCombo->getText().c_str();
        return s_Return.c_str();
    }

    int count = (int)pCombo->getItemCount();
    if (index < 0 || index >= count)
        return "";

    CEGUI::ListboxItem* pItem = pCombo->getListboxItemFromIndex(index);
    if (!pItem)
        return "";

    s_Return = pItem->getText().c_str();
    return s_Return.c_str();
}


bool CGUIComboBox_Impl::SetItemText(int index, const char* szText)
{
    auto* pCombo = reinterpret_cast<CEGUI::Combobox*>(m_pWindow);
    if (!pCombo || !szText)
        return false;

    int count = (int)pCombo->getItemCount();
    if (index < 0 || index >= count)
        return false;

    CEGUI::ListboxItem* pItem = pCombo->getListboxItemFromIndex(index);
    if (!pItem)
        return false;

    pItem->setText(CGUI_Impl::GetUTFString(szText), NULL);

    if (pItem->isSelected())
        pCombo->setText(CGUI_Impl::GetUTFString(szText));

    return true;
}


CGUIListItem* CGUIComboBox_Impl::GetItemByIndex(int index)
{
    auto* pCombo = reinterpret_cast<CEGUI::Combobox*>(m_pWindow);
    if (!pCombo)
        return nullptr;

    int count = (int)pCombo->getItemCount();
    if (index < 0 || index >= count)
        return nullptr;

    CEGUI::ListboxItem* pCEGUIItem = pCombo->getListboxItemFromIndex(index);
    if (!pCEGUIItem)
        return nullptr;

    return GetListItem(pCEGUIItem);
}


bool CGUIComboBox_Impl::SetSelectedItemByIndex(int index)
{
    auto* pCombo = reinterpret_cast<CEGUI::Combobox*>(m_pWindow);
    if (!pCombo)
        return false;

    pCombo->clearAllSelections();

    if (index == -1)
    {
        pCombo->setText(storedCaption);
        return true;
    }

    int count = (int)pCombo->getItemCount();
    if (index < 0 || index >= count)
        return false;

    CEGUI::ListboxItem* pItem = pCombo->getListboxItemFromIndex(index);
    if (!pItem)
        return false;

    pItem->setSelected(true);
    pCombo->setText(pItem->getText());
    return true;
}


void CGUIComboBox_Impl::Clear()
{
    auto* pCombo = reinterpret_cast<CEGUI::Combobox*>(m_pWindow);
    if (!pCombo)
        return;

    auto* pList = pCombo->getDropList();
    if (pList)
    {
        // ВАЖНО: removeItem НЕ удаляет объект item, потому что AutoDeleted(false)
        while (pList->getItemCount() > 0)
        {
            CEGUI::ListboxItem* item = pList->getListboxItemFromIndex(0);
            pList->removeItem(item);
        }
    }

    for (auto it = m_Items.begin(); it != m_Items.end(); ++it)
        delete it->second;

    m_Items.clear();
    m_pWindow->setText(storedCaption);
}



bool CGUIComboBox_Impl::IsOpen()
{
    return reinterpret_cast<CEGUI::Combobox*>(m_pWindow)->isDropDownListVisible();
}

void CGUIComboBox_Impl::SetReadOnly(bool bReadonly)
{
    reinterpret_cast<CEGUI::Combobox*>(m_pWindow)->setReadOnly(bReadonly);
}

CGUIListItem_Impl* CGUIComboBox_Impl::GetListItem(CEGUI::ListboxItem* pItem)
{
    CFastHashMap<CEGUI::ListboxItem*, CGUIListItem_Impl*>::iterator it;
    it = m_Items.find(pItem);
    if (it == m_Items.end())
        return NULL;

    return it->second;
}

size_t CGUIComboBox_Impl::GetItemCount()
{
    return reinterpret_cast<CEGUI::Combobox*>(m_pWindow)->getItemCount();
}

void CGUIComboBox_Impl::SetSelectionHandler(GUI_CALLBACK Callback)
{
    m_OnSelectChange = Callback;
}

void CGUIComboBox_Impl::SetDropListRemoveHandler(GUI_CALLBACK Callback)
{
    m_OnDropListRemoved = Callback;
}

bool CGUIComboBox_Impl::Event_OnSelectionAccepted(const CEGUI::EventArgs& e)
{
    if (m_OnSelectChange)
        m_OnSelectChange(reinterpret_cast<CGUIElement*>(this));
    return true;
}

bool CGUIComboBox_Impl::Event_OnDropListRemoved(const CEGUI::EventArgs& e)
{
    if (m_OnDropListRemoved)
        m_OnDropListRemoved(reinterpret_cast<CGUIElement*>(this));
    return true;
}

void CGUIComboBox_Impl::ShowDropList()
{
    reinterpret_cast<CEGUI::Combobox*>(m_pWindow)->showDropList();
    reinterpret_cast<CEGUI::Combobox*>(m_pWindow)->setSingleClickEnabled(true);
}

void CGUIComboBox_Impl::HideDropList()
{
    reinterpret_cast<CEGUI::Combobox*>(m_pWindow)->hideDropList();
}
