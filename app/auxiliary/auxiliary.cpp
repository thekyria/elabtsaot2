
#include "auxiliary.h"
using namespace elabtsaot;


#include <fstream> // ofstream;
#include <cstdint>
#include <ios>
#include <ostream>
#include <string>
#include <vector>
#include <QByteArray>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <cstddef>
#include <QLayout>
#include <QWidget>
#include <QLayoutItem>

std::string auxiliary::sha1Digest( std::string const& input ){
  // Up to the first null character, as the earlier implementation did
  QByteArray const hash = QCryptographicHash::hash(
      QByteArray(input.c_str()), QCryptographicHash::Sha1);
  // The five 32-bit words of the digest, from its 20 bytes, big-endian
  SHA1Digest digest{};
  for (int i = 0; i < hash.size(); ++i) {
    unsigned int& word = digest.at(static_cast<size_t>(i / 4));
    word = (word << 8U) | static_cast<unsigned char>(hash.at(i));
  }
  return SHA1toStr(digest);
}

void auxiliary::stayAlive(){
  QCoreApplication::processEvents();
}

int auxiliary::log_vector( std::vector<uint32_t> const& vec,
                           int indexOffset,
                           std::string const& mode,
                           std::ostream& ostr ){

  for (int k = 0 ; k != static_cast<int>(vec.size()) ; ++k){
    if ( ostr.bad() )
      // Error outputting conf to ostr!
      return 1;
    ostr.width(4);
    ostr.fill('0');
    ostr << (k+indexOffset);
    ostr << " : ";
    ostr.width(32);
    ostr.fill('0');
    ostr << std::right << dec2bin( vec[k] );

    ostr << " ";
//    ostr.fill(' ');
    if ( mode == "dec" ){
      ostr.width(10);
      ostr << vec[k];
    } else if ( mode == "hex" ){
      ostr << "0x";
      ostr.width(8);
      ostr << std::hex << vec[k] << std::dec;
    } else if ( mode == "both" ){
      ostr.width(10);
      ostr << vec[k] << " ";
      ostr << "0x";
      ostr.width(8);
      ostr << std::hex << vec[k] << std::dec;
    }
    ostr << std::endl;
  }

  ostr.fill(' ');
  return 0;
}

int auxiliary::log_vector( std::vector<uint32_t> const& vec,
                           int indexOffset,
                           std::string const& mode,
                           std::string const& fname) {


  std::ofstream ofstr;
  ofstr.open( fname, std::ios::trunc);
  if ( ofstr.is_open() ){
    for (int k = 0 ; k != static_cast<int>(vec.size()) ; ++k){
      if ( ofstr.bad() )
        // Error outputting conf to ofstr!
        return 3;
      ofstr.width(4);
      ofstr.fill('0');
      ofstr << (k+indexOffset);
      ofstr << " : ";
      ofstr.width(32);
      ofstr.fill('0');
      ofstr << std::right << dec2bin( vec[k] );

      ofstr << " ";
//      ofstr.fill(' ');
      if ( mode == "dec" ){
        ofstr.width(10);
        ofstr << vec[k];
      } else if ( mode == "hex" ){
        ofstr << "0x";
        ofstr.width(8);
        ofstr << std::hex << vec[k] << std::dec;
      }else if ( mode == "both" ){
        ofstr.width(10);
        ofstr << vec[k] << " ";
        ofstr << "0x";
        ofstr.width(8);
        ofstr << std::hex << vec[k] << std::dec;
      }
      ofstr << std::endl;
    }
    ofstr.close();
  } else{
    // Error opening the file
    return 2;
  }

  return 0;
}

void auxiliary::clearQLayout(QLayout *layout){
  QLayoutItem *item = nullptr;

  if ( layout != nullptr ){
    while((item = layout->takeAt(0))) {
      if (item->layout()) {
        clearQLayout(item->layout());
        delete item->layout();
      }
      if (item->widget()) {
        delete item->widget();
      }
      if (item->spacerItem()){
        delete item->spacerItem();
      }
      delete item;
    }
  }
  return;
}
