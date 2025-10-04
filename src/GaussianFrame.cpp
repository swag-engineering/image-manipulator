#include "GaussianFrame.hpp"
#include "Kernel.hpp"

#include <QVBoxLayout>

#include <numbers>
#include <algorithm>

GaussianFrame::GaussianFrame(QWidget* parent)
	: EmptyFrame(parent),
	vectorSize_{500}
{
	x_.resize(vectorSize_);
	y_.resize(vectorSize_);

	muValue_ = 0.0;
	sigmaValue_ = 1.0;

	QVBoxLayout* mainLayout = new QVBoxLayout(this);

	const double xLimitLow = -1;
	const double xLimitHeigh = 1;
	const double yLimitLow = 0;
	const double yLimitHeigh = 1;

	for (unsigned int i=0; i<vectorSize_; i++)
	{
		x_[i] = xLimitLow + i * (std::abs(xLimitLow) + std::abs(xLimitHeigh)) / static_cast<double>(vectorSize_);
	}

	customPlot_ = new QCustomPlot;
	mainLayout->addWidget(customPlot_);
	customPlot_->setFixedSize(QSize(this->width(), this->width()*0.8));
	customPlot_->setBackground(this->palette().brush(QPalette::Window));
	customPlot_->xAxis->setRange(xLimitLow, xLimitHeigh);
	customPlot_->yAxis->setRange(yLimitLow, yLimitHeigh);	
	customPlot_->addGraph();

	QLabel* formulaLabel = new QLabel;
	mainLayout->addWidget(formulaLabel);
	formulaLabel->setAlignment(Qt::AlignCenter);
	QPixmap formulaImage;
	// make an absolute path workaround
	formulaImage.load("./img/gaussian_formula.png");
	formulaLabel->setPixmap(formulaImage);

	QHBoxLayout* sigmaLayout = new QHBoxLayout;
	mainLayout->addLayout(sigmaLayout);
	QLabel* sigmaLabel = new QLabel("σ: ");
	sigmaLayout->addWidget(sigmaLabel);
	QSlider* sigmaSlider = new QSlider;
	sigmaLayout->addWidget(sigmaSlider);
	sigmaSlider->setOrientation(Qt::Horizontal);
	sigmaSlider->setFixedWidth(150);
	sigmaSlider->setMinimumHeight(sigmaSlider->sizeHint().height());
	connect(sigmaSlider, SIGNAL(valueChanged(int)), this, SLOT(sigmaSliderChanged(int)));
	sigmaSlider->setSliderPosition(20);
	sigmaLayout->addStretch(1);

	QHBoxLayout* muLayout = new QHBoxLayout;
	mainLayout->addLayout(muLayout);
	QLabel* muLabel = new QLabel("μ: ");
	muLayout->addWidget(muLabel);

	QSlider* muSlider = new QSlider;
	muLayout->addWidget(muSlider);
	muSlider->setOrientation(Qt::Horizontal);
	muSlider->setFixedWidth(150);
	muSlider->setMinimumHeight(muSlider->sizeHint().height());
	connect(muSlider, SIGNAL(valueChanged(int)), this, SLOT(muSliderChanged(int)));
	muSlider->setSliderPosition(50);
	muLayout->addStretch(1);

	QHBoxLayout* kernelLayout = new QHBoxLayout;
	mainLayout->addLayout(kernelLayout);
	QLabel* kernelLabel = new QLabel("Kernel size: ");
	kernelLayout->addWidget(kernelLabel);

	kernelSpinBox_ = new QSpinBox();
	kernelLayout->addWidget(kernelSpinBox_);
	kernelLayout->addStretch(1);
	//Make workaround to make text in lineedit notselectable on focus
	if (QLineEdit* le = kernelSpinBox_->findChild<QLineEdit*>()) {
		le->setReadOnly(true);
	}
	kernelSpinBox_->setRange(3, 15);
	kernelSpinBox_->setSingleStep(2);
	kernelSpinBox_->setFixedSize(40, 20);
}

void GaussianFrame::muSliderChanged(int value)
{
	muValue_ = (double)value/10 - 5;
	redrawPlot();
}

void GaussianFrame::sigmaSliderChanged(int value)
{
	sigmaValue_ = pow(1.2, (double)value/20) - 0.6;
	redrawPlot();
}

void GaussianFrame::redrawPlot()
{
	for (unsigned int i = 0; i < vectorSize_; ++i)
	{
		y_[i] = (1.0 / (sigmaValue_ * std::sqrt(2.0 * std::numbers::pi)))
				* std::exp(-( (x_[i] - muValue_) * (x_[i] - muValue_) ) / (2.0 * sigmaValue_ * sigmaValue_));
	}
	customPlot_->graph(0)->setData(x_, y_);
	customPlot_->replot();
}

Kernel GaussianFrame::getKernel()
{
	return Kernel((unsigned int)kernelSpinBox_->value(), &GaussianFrame::translator, this, true);
}

double GaussianFrame::getValue(int y, int x)
{
	const unsigned int size = static_cast<unsigned int>(kernelSpinBox_->value());
	const double middleX = static_cast<double>(x) - static_cast<double>(size - 1) / 2.0;
	const double middleY = static_cast<double>(y) - static_cast<double>(size - 1) / 2.0;
	const double distance = std::sqrt(middleX*middleX + middleY*middleY) * (2.0*(size - 1) - 1.0) / (2.0*(size - 1));
	const double distanceSigned = (middleX < 0.0) ? -distance : distance;
	const double distanceNormalized = distanceSigned / std::sqrt(2.0 * (size - 1) * (size - 1));

	int idx = static_cast<int>(std::lround((vectorSize_ - 1) / 2.0 + (vectorSize_ - 1) * distanceNormalized));
	idx = std::clamp(idx, 0, static_cast<int>(vectorSize_ - 1));

	return y_[idx];
}

double GaussianFrame::translator(void* context, int y, int x)
{
	return static_cast<GaussianFrame*>(context)->getValue(y, x);
}