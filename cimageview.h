

#ifndef CIMAGEVIEW_H
#define CIMAGEVIEW_H

#include <QGraphicsView>
#include <QGraphicsRectItem>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QRectF>

class CImageView : public QGraphicsView
{
    Q_OBJECT

public:
    explicit CImageView(QWidget *parent = nullptr);

signals:
    void rectangleCreated(const QRectF& rect);

    void rectangleModified(
        int indexAnnotation,
        const QRectF& rect
        );

    void rectangleDeleted(int indexAnnotation);

    void navigationRequested(int direction);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    QPointF m_startPoint;

    QGraphicsRectItem* m_rectangle = nullptr;

    bool m_drawing = false;
    bool m_moving = false;
    bool m_resizing = false;
    bool m_panning = false;

    QRectF m_initialRect;

    QPoint m_lastMousePosition;

    QGraphicsRectItem* rectangleSelectionne() const;
};

#endif
