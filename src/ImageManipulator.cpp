#include "ImageManipulator.hpp"
#include "GaussianFrame.hpp"
#include "CustomFrame3x3.hpp"
#include "EmptyFrame.hpp"
#include "ImageWindow.hpp"

#include <QThread>


ImageManipulator::ImageManipulator(QWidget *parent)
	: QWidget(parent)
{
	setFixedSize(QSize(420, 480));
	setWindowTitle(" ");

	QHBoxLayout* mainLayout = new QHBoxLayout(this);

	QVBoxLayout* leftPanelLayout = new QVBoxLayout;
	mainLayout->addLayout(leftPanelLayout);
	QVBoxLayout* managmentLayout = new QVBoxLayout;
	mainLayout->addLayout(managmentLayout);

	const QSize buttonSize = QSize(75, 30);
	openButton_ = new QPushButton("Open");
	openButton_->setFixedSize(buttonSize);
	managmentLayout->addWidget(openButton_);
	connect(openButton_, SIGNAL(clicked()), this, SLOT(openImage()));

	reloadButton_ = new QPushButton("Reload");
	reloadButton_->setFixedSize(buttonSize);
	managmentLayout->addWidget(reloadButton_);
	connect(reloadButton_, &QPushButton::clicked, [=]() {
		dialog_->reload();
	});

	saveButton_ = new QPushButton("Save");
	saveButton_->setFixedSize(buttonSize);
	managmentLayout->addWidget(saveButton_);
	connect(saveButton_, SIGNAL(clicked()), this, SLOT(saveImage()));

	applyButton_ = new QPushButton("Apply");
	applyButton_->setFixedSize(buttonSize);
	managmentLayout->addWidget(applyButton_);
	connect(applyButton_, SIGNAL(clicked()), this, SLOT(applyFilter()));

	managmentLayout->addStretch();

	QHBoxLayout* selectorLayout = new QHBoxLayout;

	leftPanelLayout->addLayout(selectorLayout);
	selectorLayout->addStretch();
	filterSelector_ = new QComboBox();
	filterSelector_->setFixedSize(QSize(220, 30));
	selectorLayout->addWidget(filterSelector_);
	selectorLayout->addStretch();

	frameLayout_ = new QHBoxLayout;
	leftPanelLayout->addLayout(frameLayout_);

	filterSelectionMap_["--"] = &createFrameInstance<EmptyFrame>;
	filterSelectionMap_["Gaussian filter"] = &createFrameInstance<GaussianFrame>;
	filterSelectionMap_["Custom 3x3 filter"] = &createFrameInstance<CustomFrame3x3>;

	for (const QString& element : filterSelectionMap_.keys())
	{
    	filterSelector_->addItem(element);
  	}

	int idx = filterSelector_->findText("--");
	if (idx >= 0) {
		filterSelector_->setCurrentIndex(idx);
	}
  	frameLayout_->addStretch();
	frame_ = filterSelectionMap_.value("--")();
  	frameLayout_->addWidget(frame_);
  	frameLayout_->addStretch();
	connect(filterSelector_, &QComboBox::currentTextChanged, this, &ImageManipulator::filterChanged);

	setPanelEnabled(false);
}

void ImageManipulator::filterChanged(const QString &filterName)
{
	frameLayout_->removeWidget(frame_);
	delete frame_;
	QMap<QString, BaseFrame*(*)()>::iterator it = filterSelectionMap_.find(filterName);
	if (it == filterSelectionMap_.end())
	{
		return;
	}

	BaseFrame* (*creator)() = it.value();
	frame_ = creator();
	frameLayout_->insertWidget(frameLayout_->count() - 1, frame_);
}

void ImageManipulator::openImage()
{
	QString imagePath = QFileDialog::getOpenFileName(
		this,
		"Open image",
		".",
		"Images (*.jpg *.jpeg *.png *.bmp)"
	);

	if (imagePath.isEmpty())
	{
		return;
	}

	if (dialog_)
	{
		dialog_->close();
	}

	dialog_ = new ImageWindow(imagePath, this);

	connect(dialog_, &ImageWindow::windowClosed, this, [this]() {
		setPanelEnabled(false);
		openButton_->setEnabled(true);
	});

	dialog_->setAttribute(Qt::WA_DeleteOnClose);
	setPanelEnabled(true);
	openButton_->setEnabled(false);
}

void ImageManipulator::setPanelEnabled(bool state)
{
	reloadButton_->setEnabled(state);
	saveButton_->setEnabled(state);
	applyButton_->setEnabled(state);
}

void ImageManipulator::saveImage()
{
	QString imagePath = QFileDialog::getSaveFileName(this, "Save image",
		"./untitled.jpg", "JPG (*.jpg *.jpeg)");
	if(imagePath == "")
		return;

	dialog_->save(imagePath);
}

void ImageManipulator::applyFilter()
{
	try {
		Kernel kernel = frame_->getKernel();

		setPanelEnabled(false);

		QThread *thread = QThread::create([=]() {
			dialog_->apply(kernel);
		});

		connect(thread, &QThread::finished, this, [this, thread]() {
			setPanelEnabled(true);
			thread->deleteLater();
		});

		thread->start();
	} catch (std::runtime_error &ex) {
		errorBox(ex.what());
		return;
	}
}

void ImageManipulator::errorBox(QString text)
{
	QMessageBox messageBox;
	messageBox.critical(0,"Error", text);
	messageBox.setFixedSize(500,200);	
}

void ImageManipulator::warningBox(QString text)
{
	QMessageBox messageBox;
	messageBox.warning(0,"Warning", text);
	messageBox.setFixedSize(500,200);	
}