#ifndef IMAGE_MANIPULATOR_IMAGE_MANIPULATOR_H
#define IMAGE_MANIPULATOR_IMAGE_MANIPULATOR_H

#include <QComboBox>
#include <QPushButton>
#include <QHBoxLayout>
#include <QString>
#include <QMap>

class JpegImage;
class BaseFrame;
class ImageWindow;


template<typename T> BaseFrame* createFrameInstance()
{
	return new T;
}

class ImageManipulator : public QWidget
{
	Q_OBJECT
public:
	explicit ImageManipulator(QWidget *parent = nullptr);

private:
	QHBoxLayout* frameLayout_;
	QPushButton* openButton_;
	QPushButton* reloadButton_;
	QPushButton* saveButton_;
	QPushButton* applyButton_;
	BaseFrame* frame_;
	QComboBox* filterSelector_;

	ImageWindow* dialog_;
	QThread* thread_;

	QMap<QString, BaseFrame*(*)()> filterSelectionMap_;

	void errorBox(QString text);
	void warningBox(QString text);

public slots:
	void setPanelEnabled(bool state);
	void filterChanged(const QString& filterName);
	void openImage();
	void applyFilter();
	void saveImage();
		
};

#endif