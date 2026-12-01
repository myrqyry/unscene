#pragma once
#include "appearance.hpp"
#include <QDialog>
#include <QDialogButtonBox>
#include <QComboBox>
#include <QColorDialog>
#include <QFileDialog>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QFormLayout>
#include <QTimer>
#include <memory>
#include "runtime/asset-worker.hpp"

class AppearanceDialog:public QDialog {
 Appearance draft;
 QComboBox *mode;
 QLabel *preview;
 QPushButton *colorButton,*importButton;
 using ArtworkWorker=starter::runtime::AssetWorker<QString,QByteArray,1>;
 std::unique_ptr<ArtworkWorker> loader;
 QTimer *assetTimer=nullptr;
 QDialogButtonBox *buttons=nullptr;
 QLabel *loadStatus=nullptr;
 bool pending=false;
 void cancelArtwork(){
  if(loader)loader->cancel(0);
  pending=false;assetTimer->stop();buttons->button(QDialogButtonBox::Ok)->setEnabled(true);loadStatus->clear();
 }
 void finishArtwork(){
  if(!pending||!loader)return;
  auto result=loader->take(0);if(!result)return;
  cancelArtwork();
  if(result->isEmpty()){loadStatus->setText("Could not read this image, or it exceeds the import limit.");return;}
  draft.image=std::move(*result);draft.mode="custom";
  {QSignalBlocker blocker(mode);mode->setCurrentIndex(mode->findData("custom"));}
  updatePreview();
 }

 void updatePreview(){
  auto pix=appearancePixmap(draft,palette(),QSize(96,64));
  preview->setPixmap(pix);
  if(pix.isNull())preview->setText("Automatic thumbnail");
  colorButton->setText(draft.color.isValid()?draft.color.name():"Theme default");
  if(draft.color.isValid()){
   QPixmap swatch(16,16);swatch.fill(draft.color);colorButton->setIcon(QIcon(swatch));
  }else colorButton->setIcon(QIcon());
  importButton->setText(draft.mode=="custom"&&!draft.image.isEmpty()?"Replace image…":"Choose image…");
 }
public:
 AppearanceDialog(const QString&title,const Appearance&initial,QWidget*parent):QDialog(parent),draft(initial){
  setWindowTitle("Appearance — "+title);setMinimumWidth(310);
  auto*l=new QVBoxLayout(this);
  preview=new QLabel(this);preview->setAlignment(Qt::AlignCenter);preview->setMinimumHeight(70);l->addWidget(preview);
  auto*form=new QFormLayout;
  mode=new QComboBox(this);mode->addItem("Automatic snapshot / source icon","auto");
  const QStringList ids={"star","heart","camera","game","music","mic","chat","screen","image","folder","moon","bolt","layers"};
  for(const auto&id:ids){Appearance a;a.mode=id;auto label=id;label[0]=label[0].toUpper();mode->addItem(QIcon(appearancePixmap(a,palette(),QSize(24,24))),label,id);}
  mode->addItem("Custom image or icon file","custom");
  mode->setCurrentIndex(qMax(0,mode->findData(draft.mode)));
  form->addRow("Artwork",mode);
  importButton=new QPushButton(this);form->addRow("",importButton);
  auto*colors=new QHBoxLayout;colorButton=new QPushButton(this);colors->addWidget(colorButton);
  auto*clearColor=new QPushButton("Clear",this);colors->addWidget(clearColor);form->addRow("Row color",colors);
  l->addLayout(form);
  auto*hint=new QLabel("Applies to this scene or source everywhere in Unscene. Does not change OBS output.",this);hint->setWordWrap(true);l->addWidget(hint);
  loadStatus=new QLabel(this);loadStatus->setWordWrap(true);l->addWidget(loadStatus);
  buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel|QDialogButtonBox::Reset,this);l->addWidget(buttons);
  assetTimer=new QTimer(this);assetTimer->setInterval(25);
  connect(assetTimer,&QTimer::timeout,this,[this]{finishArtwork();});
  auto chooseImage=[this]{
   auto path=QFileDialog::getOpenFileName(this,"Choose artwork",QString(),"Images (*.png *.jpg *.jpeg *.webp *.bmp *.svg *.ico);;All files (*)",nullptr,QFileDialog::DontUseNativeDialog);
   if(path.isEmpty())return false;
   return requestArtwork(path);
  };
  connect(mode,&QComboBox::currentIndexChanged,this,[this,chooseImage](int){
   const auto next=mode->currentData().toString();
   if(next=="custom"&&draft.image.isEmpty()){
    chooseImage();
    {QSignalBlocker blocker(mode);mode->setCurrentIndex(mode->findData(draft.mode));}return;
   }
   cancelArtwork();draft.mode=next;updatePreview();
  });
  connect(importButton,&QPushButton::clicked,this,[chooseImage]{chooseImage();});
  connect(colorButton,&QPushButton::clicked,this,[this]{
   auto color=QColorDialog::getColor(draft.color.isValid()?draft.color:palette().color(QPalette::Highlight),this,"Row color",QColorDialog::DontUseNativeDialog);
   if(color.isValid()){draft.color=color;updatePreview();}
  });
  connect(clearColor,&QPushButton::clicked,this,[this]{draft.color=QColor();updatePreview();});
  connect(buttons->button(QDialogButtonBox::Reset),&QPushButton::clicked,this,[this]{
   cancelArtwork();draft=Appearance{};{QSignalBlocker blocker(mode);mode->setCurrentIndex(0);}updatePreview();
  });
  connect(buttons,&QDialogButtonBox::accepted,this,&QDialog::accept);
  connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
  updatePreview();
 }
 bool requestArtwork(const QString &path){
  if(path.isEmpty())return false;
  try{
   if(!loader)loader=std::make_unique<ArtworkWorker>([](const QString &file)->std::optional<QByteArray>{try{return importArtwork(file);}catch(...){return QByteArray{};}});
   if(!loader->request(0,path))return false;
  }catch(...){cancelArtwork();loadStatus->setText("Artwork loader unavailable.");return false;}
  pending=true;loadStatus->setText("Loading artwork…");buttons->button(QDialogButtonBox::Ok)->setEnabled(false);assetTimer->start();return true;
 }
 bool artworkPending()const{return pending;}
 Appearance value()const{return draft;}
};
