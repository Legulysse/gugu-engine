////////////////////////////////////////////////////////////////
// Header

#include "Gugu/Common.h"
#include "Gugu/Element/2D/ElementSpriteGroup.h"

////////////////////////////////////////////////////////////////
// Includes

#include "Gugu/Element/ElementData.h"
#include "Gugu/Element/ElementUtility.h"
#include "Gugu/Resources/ManagerResources.h"
#include "Gugu/Resources/ElementWidget.h"
#include "Gugu/Window/Renderer.h"
#include "Gugu/Resources/Texture.h"
#include "Gugu/Resources/ImageSet.h"
#include "Gugu/System/Container.h"
#include "Gugu/System/String.h"
#include "Gugu/Math/MathUtility.h"
#include "Gugu/Debug/Logger.h"

#include <SFML/Graphics/RenderTarget.hpp>

////////////////////////////////////////////////////////////////
// File Implementation

namespace gugu {

ElementSpriteGroupItem::ElementSpriteGroupItem()
    : m_cachedVertexCount(0)
{
}

ElementSpriteGroupItem::~ElementSpriteGroupItem()
{
}

void ElementSpriteGroupItem::RaiseDirtyVertices()
{
    ElementSpriteBase::RaiseDirtyVertices();

    if (ElementSpriteGroup* parentSpriteGroup = GetParentSpriteGroup())
    {
        parentSpriteGroup->RaiseNeedRecompute();
    }
}

void ElementSpriteGroupItem::OnParentChanged()
{
    if (m_parent && dynamic_cast<ElementSpriteGroup*>(m_parent) == nullptr)
    {
        assert(false);
        GetLogEngine()->Print(ELog::Error, ELogEngine::Element, "A SpriteGroupItem has been attached to an unsupported parent type (should be a SpriteGroup)");
    }
}

void ElementSpriteGroupItem::OnTransformChanged()
{
    RaiseDirtyVertices();
}

void ElementSpriteGroupItem::OnVisibleChanged()
{
    RaiseDirtyVertices();
}

ElementSpriteGroup* ElementSpriteGroupItem::GetParentSpriteGroup() const
{
    assert(m_parent == nullptr || dynamic_cast<ElementSpriteGroup*>(m_parent) != nullptr);
    return dynamic_cast<ElementSpriteGroup*>(m_parent);
}

bool ElementSpriteGroupItem::HasDirtyVertices() const
{
    return m_dirtyVertices;
}

size_t ElementSpriteGroupItem::RecomputeVertexCount()
{
    m_cachedVertexCount = ElementSpriteBase::GetRequiredVertexCount();
    return m_cachedVertexCount;
}

size_t ElementSpriteGroupItem::GetCachedVertexCount() const
{
    return m_cachedVertexCount;
}

size_t ElementSpriteGroupItem::RecomputeItemVertices(sf::VertexArray& vertices, size_t indexFirstVertex)
{
    m_dirtyVertices = false;

    ElementSpriteBase::RecomputeVerticesPositionAndTextureCoords(&vertices[indexFirstVertex]);
    ElementSpriteBase::RecomputeVerticesColor(&vertices[indexFirstVertex], m_cachedVertexCount);

    // Combine generated vertices with the item transform.
    const sf::Transform& transform = GetTransform();
    for (size_t i = 0; i < m_cachedVertexCount; ++i)
    {
        vertices[indexFirstVertex + i].position = transform * vertices[indexFirstVertex + i].position;
    }

    return m_cachedVertexCount;
}

bool ElementSpriteGroupItem::LoadFromDataImpl(ElementDataContext& context)
{
    if (!ElementSpriteBase::LoadFromDataImpl(context))
        return false;

    ElementSpriteGroupItemData* spriteGroupItemData = dynamic_cast<ElementSpriteGroupItemData*>(context.data);

    ElementSpriteGroup* parentSpriteGroup = GetParentSpriteGroup();
    if (parentSpriteGroup && parentSpriteGroup->GetImageSet())
    {
        SubImage* subImage = parentSpriteGroup->GetImageSet()->GetSubImage(spriteGroupItemData->subImageName);
        SetSubRect(!subImage ? sf::IntRect() : subImage->GetRect(), false);
    }

    return true;
}


ElementSpriteGroup::ElementSpriteGroup()
    : m_imageSet(nullptr)
    , m_texture(nullptr)
    , m_forceRecomputeFromIndex(system::InvalidIndex)
{
}

ElementSpriteGroup::~ElementSpriteGroup()
{
    ClearStdVector(m_items);
}

bool ElementSpriteGroup::LoadFromWidget(const std::string& elementWidgetID)
{
    return LoadFromWidget(GetResources()->GetElementWidget(elementWidgetID));
}

bool ElementSpriteGroup::LoadFromWidget(ElementWidget* elementWidget)
{
    if (elementWidget)
    {
        DeleteAllChildren();

        return elementWidget->LoadElementFromWidget(this);
    }

    return false;
}

void ElementSpriteGroup::SetTexture(const std::string& _strTexturePath)
{
    SetTexture(GetResources()->GetTexture(_strTexturePath));
}

void ElementSpriteGroup::SetTexture(Texture* _pTexture)
{
    m_texture = _pTexture;
}

Texture* ElementSpriteGroup::GetTexture() const
{
    return m_texture;
}

ImageSet* ElementSpriteGroup::GetImageSet() const
{
    return m_imageSet;
}

void ElementSpriteGroup::OnSizeChanged()
{
    for (size_t i = 0; i < m_items.size(); ++i)
    {
        m_items[i]->ComputeUnifiedDimensionsFromParent();
    }
}

void ElementSpriteGroup::RenderImpl(RenderPass& _kRenderPass, const sf::Transform& _kTransformSelf)
{
    // TODO: maybe need a parameter to bypass this check ? or an option for auto-bounds ?
    sf::FloatRect kGlobalTransformed = _kTransformSelf.transformRect(sf::FloatRect(Vector2::Zero_f, m_size));
    if (m_texture && m_texture->GetSFTexture()
        && _kRenderPass.rectViewport.findIntersection(kGlobalTransformed))
    {
        if (m_vertices.getVertexCount() > 0)
        {
            sf::RenderStates states;
            states.transform = _kTransformSelf;
            states.texture = m_texture->GetSFTexture();
            states.blendMode = m_blendMode;
            _kRenderPass.target->draw(m_vertices, states);

            //Stats
            if (_kRenderPass.frameInfos)
            {
                // TODO: special stat category for ElementSpriteGroup
                _kRenderPass.frameInfos->statDrawCalls += 1;
                _kRenderPass.frameInfos->statTriangles += (int)m_vertices.getVertexCount() / 3;

                // TODO: Render items bounds ?
            }
        }
    }

    // Render items children if needed (we dont want a full call on the base Render() method here).
    // TODO: This will NOT get called if the SpriteGroup itself is not rendered because of renderpass check.
    // - I probably should move the renderpass check inside RenderImpl to fix this dependency and regroup actual rendering checks where rendering happens.
    for (size_t i = 0; i < m_items.size(); ++i)
    {
        // Note: We need the same m_isVisible check as in the Render method.
        // TODO: Add a dedicated protected method to only check m_isVisible, to use both here and in Element::Render ?
        if (m_items[i]->GetChildCount() > 0 && m_items[i]->IsVisible())
        {
            const sf::Transform combinedTransform = _kTransformSelf * m_items[i]->GetTransform();
            const auto& children = m_items[i]->GetChildren();

            for (size_t ii = 0; ii < children.size(); ++ii)
            {
                children[ii]->Render(_kRenderPass, combinedTransform);
            }
        }
    }
}

void ElementSpriteGroup::RecomputeImpl()
{
    // This index is used to trigger a cascading recompute of every item following the force recompute.
    // It is needed because vertices may not be in sync with their associated item.
    // Note: Another option could be to directly move vertices in the array (item delete/hide should be a single memcpy).
    size_t forceRecomputeIndex = m_forceRecomputeFromIndex;    // system::InvalidIndex;

    size_t totalVertexCount = 0;
    for (size_t i = 0; i < m_items.size(); ++i)
    {
        size_t cachedVertexCount = m_items[i]->GetCachedVertexCount();

        // Notes:
        // - If the cachedVertexCount is different from currentVertexCount, trigger a cascading recompute.
        // - If the item was visible and is now hidden, cachedVertexCount will be different from currentVertexCount and trigger a cascading recompute.
        size_t currentVertexCount = 0;
        if (m_items[i]->IsVisible())
        {
            currentVertexCount = m_items[i]->RecomputeVertexCount();
            totalVertexCount += currentVertexCount;
        }

        if (cachedVertexCount != currentVertexCount && i < forceRecomputeIndex)
        {
            forceRecomputeIndex = i;
        }
    }

    // Reset vertices
    m_vertices.setPrimitiveType(sf::PrimitiveType::Triangles);
    m_vertices.resize(totalVertexCount);

    if (totalVertexCount > 0)
    {
        size_t indexItemVertices = 0;
        for (size_t i = 0; i < m_items.size(); ++i)
        {
            if (m_items[i]->IsVisible())
            {
                if (i >= forceRecomputeIndex || m_items[i]->HasDirtyVertices())
                {
                    indexItemVertices += m_items[i]->RecomputeItemVertices(m_vertices, indexItemVertices);
                }
                else
                {
                    indexItemVertices += m_items[i]->GetCachedVertexCount();
                }
            }
        }
    }

    m_forceRecomputeFromIndex = system::InvalidIndex;
}

size_t ElementSpriteGroup::AddItem(ElementSpriteGroupItem* item)
{
    item->SetParent(this);
    m_items.push_back(item);

    RaiseNeedRecompute();
    return m_items.size() - 1;
}

size_t ElementSpriteGroup::InsertItem(ElementSpriteGroupItem* item, size_t index)
{
    if (index < 0 || index > m_items.size())
        return system::InvalidIndex;

    item->SetParent(this);
    StdVectorInsertAt(m_items, index, item);

    RaiseNeedRecompute();
    return index;
}

void ElementSpriteGroup::RemoveItem(ElementSpriteGroupItem* item)
{
    if (item->GetParent() != this)
        return;

    item->SetParent(nullptr);
    size_t index = StdVectorIndexOf(m_items, item);
    StdVectorRemoveAt(m_items, index);

    m_forceRecomputeFromIndex = Min(index, m_forceRecomputeFromIndex);
    RaiseNeedRecompute();
}

void ElementSpriteGroup::DeleteItem(ElementSpriteGroupItem* item)
{
    if (item->GetParent() != this)
        return;

    item->SetParent(nullptr);
    size_t index = StdVectorIndexOf(m_items, item);
    StdVectorDeleteAndRemoveAt(m_items, index);

    m_forceRecomputeFromIndex = Min(index, m_forceRecomputeFromIndex);
    RaiseNeedRecompute();
}

ElementSpriteGroupItem* ElementSpriteGroup::GetItem(size_t _iIndex) const
{
    if (_iIndex < 0 || _iIndex >= m_items.size())
        return nullptr;
    return m_items[_iIndex];
}

const std::vector<ElementSpriteGroupItem*>& ElementSpriteGroup::GetItems() const
{
    return m_items;
}

void ElementSpriteGroup::UpdateItemsColor(const sf::Color& color)
{
    for (const auto& item : m_items)
    {
        item->SetColor(color);
    }
}

void ElementSpriteGroup::UpdateItemsColorAlpha(uint8 alpha)
{
    for (const auto& item : m_items)
    {
        item->SetColorAlpha(alpha);
    }
}

void ElementSpriteGroup::SetBlendMode(const sf::BlendMode& blendMode)
{
    m_blendMode = blendMode;
}

const sf::BlendMode& ElementSpriteGroup::GetBlendMode() const
{
    return m_blendMode;
}

bool ElementSpriteGroup::LoadFromDataImpl(ElementDataContext& context)
{
    if (!Element::LoadFromDataImpl(context))
        return false;

    ElementSpriteGroupData* spriteGroupData = dynamic_cast<ElementSpriteGroupData*>(context.data);
    bool result = true;

    if (spriteGroupData->imageSet)
    {
        m_imageSet = spriteGroupData->imageSet;
        SetTexture(spriteGroupData->imageSet->GetTexture());
    }
    else if (spriteGroupData->texture)
    {
        SetTexture(spriteGroupData->texture);
    }
    else
    {
        return false;
    }

    size_t componentCount = spriteGroupData->components.size();
    if (componentCount > 0)
    {
        BaseElementData* backupData = context.data;

        for (size_t i = 0; i < componentCount; ++i)
        {
            ElementSpriteGroupItemData* componentData = dynamic_cast<ElementSpriteGroupItemData*>(spriteGroupData->components[i]);
            ElementSpriteGroupItem* component = new ElementSpriteGroupItem;

            AddItem(component);

            context.data = componentData;
            result &= component->LoadFromData(context);
        }

        context.data = backupData;
    }

    RaiseNeedRecompute();
    return result;
}

}   // namespace gugu
