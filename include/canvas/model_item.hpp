#pragma once

#include "canvas/shape_item.hpp"
#include <QGraphicsItem>
#include <QGraphicsScene>

// Connects a Qt item (`Base`) to the kind of shape it displays (`Model`).
template <class Base, class Model>
class Canvas::ModelItem : public Base, public ShapeItem {
public:
    QGraphicsItem *graphicsItem() final { return this; }
    ShapePtr model() const final { return model_; }
    void setModel(const ShapePtr &shape) final {
        model_ = std::static_pointer_cast<const Model>(shape);
        showGeometry();
        this->setTransformOriginPoint(anchorPoint());
        this->setRotation(model_->getAngle());
        showStyle();
        outline_.clear();
        edited_ = false;
    }
    ShapePtr editedModel() const final {
        if (!edited_) return nullptr;
        const ShapePtr current = currentModel();
        return current->toSVG() == model_->toSVG() ? nullptr : current;  // Dragged back, for example
    }
    // The shape as it is shown now.
    ShapePtr currentModel() const {
        const auto current = std::make_shared<Model>(*model_);
        storeGeometry(*current);
        current->setAngle(this->rotation());
        return current;
    }

protected:
    ModelItem() {
        this->setFlag(QGraphicsItem::ItemIsMovable);
        this->setFlag(QGraphicsItem::ItemIsSelectable);
        this->setFlag(QGraphicsItem::ItemSendsGeometryChanges);
    }

    // The anchor() of the model in item coordinates.
    virtual QPointF anchorPoint() const { return {}; }

    // Make the Qt item look like the model.
    virtual void showGeometry() = 0;
    virtual void showStyle() = 0;
    // The reverse: copies the position, size or text of the Qt item into `model`.
    virtual void storeGeometry(Model &model) const = 0;

    QVariant itemChange(QGraphicsItem::GraphicsItemChange change, const QVariant &value) override {
        if (change == QGraphicsItem::ItemPositionHasChanged || change == QGraphicsItem::ItemRotationHasChanged) edited_ = true;
        return Base::itemChange(change, value);
    }

    // Outline of what `Base` draws. Kept, because Qt asks for it on every mouse move and
    // outlining a long stroke is slow.
    const QPainterPath &outline() const {
        if (outline_.isEmpty()) outline_ = Base::shape();
        return outline_;
    }

    std::shared_ptr<const Model> model_;
    mutable QPainterPath outline_;  // Empty if it has to be found again
    bool edited_ = false;  // Whether the Qt item may differ from the model
};
