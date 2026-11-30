

#include "cimageview.h"

#include <QGraphicsScene>
#include <QPen>
#include <QScrollBar>
#include <QLineF>
#include <QGraphicsTextItem>

CImageView::CImageView(QWidget* parent)
    : QGraphicsView(parent)
{
    setFocusPolicy(Qt::StrongFocus);

    setTransformationAnchor(
        QGraphicsView::AnchorUnderMouse
        );
}

// Recuperer le rectangle selectionne
QGraphicsRectItem* CImageView::rectangleSelectionne() const
{
    if (!scene())
        return nullptr;

    for (QGraphicsItem* item : scene()->selectedItems())
    {
        QGraphicsRectItem* rectangle =
            qgraphicsitem_cast<QGraphicsRectItem*>(item);

        if (rectangle)
            return rectangle;
    }

    return nullptr;
}

// Appui sur un bouton de la souris
void CImageView::mousePressEvent(QMouseEvent* event)
{
    if (!scene() || scene()->items().isEmpty())
    {
        QGraphicsView::mousePressEvent(event);
        return;
    }

    setFocus();

    QPointF position =
        mapToScene(event->position().toPoint());

    // Deplacement de la vue
    // Deplacement de la vue
    if (event->button() == Qt::MiddleButton ||
        (event->button() == Qt::LeftButton &&
         event->modifiers().testFlag(Qt::ControlModifier)))
    {
        m_panning = true;

        m_lastMousePosition =
            event->position().toPoint();

        setCursor(Qt::ClosedHandCursor);

        event->accept();
        return;
    }

    // Selection avec le clic droit
    if (event->button() == Qt::RightButton)
    {
        scene()->clearSelection();

        for (QGraphicsItem* item : scene()->items())
        {
            QGraphicsRectItem* rectangle =
                qgraphicsitem_cast<QGraphicsRectItem*>(item);

            if (rectangle &&
                rectangle->flags().testFlag(
                    QGraphicsItem::ItemIsSelectable))
            {
                if (rectangle->rect().contains(
                        rectangle->mapFromScene(position)))
                {
                    rectangle->setSelected(true);
                    break;
                }
            }
        }

        event->accept();
        return;
    }

    // Clic gauche
    if (event->button() == Qt::LeftButton)
    {
        QGraphicsRectItem* selection =
            rectangleSelectionne();

        if (selection)
        {
            QRectF rect = selection->rect();

            QPoint coin = mapFromScene(
                selection->mapToScene(rect.bottomRight())
                );

            QPoint clic = event->position().toPoint();

            // Redimensionnement par le coin inferieur droit
            if (QLineF(QPointF(coin), QPointF(clic)).length() <= 10)
            {
                m_rectangle = selection;
                m_initialRect = rect;
                m_startPoint = position;
                m_resizing = true;

                event->accept();
                return;
            }

            // Deplacement du rectangle selectionne
            if (rect.contains(
                    selection->mapFromScene(position)))
            {
                m_rectangle = selection;
                m_initialRect = rect;
                m_startPoint = position;
                m_moving = true;

                event->accept();
                return;
            }
        }

        // Dessiner un nouveau rectangle
        if (!scene()->sceneRect().contains(position))
        {
            event->accept();
            return;
        }

        scene()->clearSelection();

        m_startPoint = position;
        m_drawing = true;

        QPen stylo(Qt::green, 2);
        stylo.setCosmetic(true);

        m_rectangle = scene()->addRect(
            QRectF(position, position),
            stylo
            );

        event->accept();
        return;
    }

    QGraphicsView::mousePressEvent(event);
}

// Mouvement de la souris
void CImageView::mouseMoveEvent(QMouseEvent* event)
{
    // Deplacer la vue
    if (m_panning)
    {
        QPoint position =
            event->position().toPoint();

        QPoint delta =
            position - m_lastMousePosition;

        horizontalScrollBar()->setValue(
            horizontalScrollBar()->value() - delta.x()
            );

        verticalScrollBar()->setValue(
            verticalScrollBar()->value() - delta.y()
            );

        m_lastMousePosition = position;

        event->accept();
        return;
    }

    QPointF position =
        mapToScene(event->position().toPoint());

    if (m_rectangle && scene())
    {
        QRectF limites = scene()->sceneRect();

        // Dessin
        if (m_drawing)
        {
            QRectF rect(m_startPoint, position);

            m_rectangle->setRect(
                rect.normalized().intersected(limites)
                );

            event->accept();
            return;
        }

        // Deplacement
        if (m_moving)
        {
            QPointF delta = position - m_startPoint;

            QRectF rect =
                m_initialRect.translated(delta);

            // Garder le rectangle dans l'image
            if (rect.left() < limites.left())
                rect.moveLeft(limites.left());

            if (rect.top() < limites.top())
                rect.moveTop(limites.top());

            if (rect.right() > limites.right())
                rect.moveRight(limites.right());

            if (rect.bottom() > limites.bottom())
                rect.moveBottom(limites.bottom());

            m_rectangle->setRect(rect);

            // Deplacer aussi le nom de la classe
            for (QGraphicsItem* enfant :
                 m_rectangle->childItems())
            {
                enfant->setPos(rect.topLeft());
            }

            event->accept();
            return;
        }

        // Redimensionnement
        if (m_resizing)
        {
            QRectF rect = m_initialRect;

            qreal droite = qBound(
                rect.left() + 1.0,
                position.x(),
                limites.right()
                );

            qreal bas = qBound(
                rect.top() + 1.0,
                position.y(),
                limites.bottom()
                );

            rect.setRight(droite);
            rect.setBottom(bas);

            m_rectangle->setRect(rect);

            event->accept();
            return;
        }
    }

    QGraphicsView::mouseMoveEvent(event);
}

// Relachement de la souris
void CImageView::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_panning &&(event->button() == Qt::MiddleButton ||  event->button() == Qt::LeftButton))
    {
        m_panning = false;

        unsetCursor();

        event->accept();
        return;
    }

    if (event->button() == Qt::LeftButton)
    {
        // Fin du dessin
        if (m_drawing && m_rectangle)
        {
            QRectF rect = m_rectangle->rect();

            delete m_rectangle;

            m_rectangle = nullptr;
            m_drawing = false;

            if (rect.width() >= 1 &&
                rect.height() >= 1)
            {
                emit rectangleCreated(rect);
            }

            event->accept();
            return;
        }

        // Fin du deplacement ou redimensionnement
        if ((m_moving || m_resizing) && m_rectangle)
        {
            int index =
                m_rectangle->data(0).toInt();

            QRectF rect = m_rectangle->rect();

            m_moving = false;
            m_resizing = false;
            m_rectangle = nullptr;

            emit rectangleModified(index, rect);

            event->accept();
            return;
        }
    }

    QGraphicsView::mouseReleaseEvent(event);
}

// Zoom avec la molette
void CImageView::wheelEvent(QWheelEvent* event)
{
    if (!scene() || scene()->items().isEmpty())
        return;

    if (m_drawing || m_moving || m_resizing || m_panning)
    {
        event->accept();
        return;
    }

    qreal facteur =
        event->angleDelta().y() > 0
            ? 1.15
            : 1.0 / 1.15;

    qreal echelle =
        transform().m11() * facteur;

    if (echelle >= 0.001 && echelle <= 20.0)
    {
        scale(facteur, facteur);
    }

    event->accept();
}

// Gestion du clavier
void CImageView::keyPressEvent(QKeyEvent* event)
{
    if (m_drawing || m_moving || m_resizing || m_panning)
    {
        event->accept();
        return;
    }

    // Supprimer un rectangle
    if (event->key() == Qt::Key_Delete)
    {
        QGraphicsRectItem* rectangle =
            rectangleSelectionne();

        if (rectangle)
        {
            int index = rectangle->data(0).toInt();

            emit rectangleDeleted(index);
        }

        event->accept();
        return;
    }

    // Image precedente
    if (event->key() == Qt::Key_Left)
    {
        emit navigationRequested(-1);

        event->accept();
        return;
    }

    // Image suivante
    if (event->key() == Qt::Key_Right)
    {
        emit navigationRequested(1);

        event->accept();
        return;
    }

    QGraphicsView::keyPressEvent(event);
}
