/*
 Get * Event.h
 *
 *  Created on: 04-05-2022
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */

#ifndef HALEVENT_H_
#define HALEVENT_H_

#include "EventInterface.h"
#include "Track.h"

#include <TClonesArray.h>
#include <TNamed.h>
#include <TObjArray.h>
#include <TString.h>

#include "Std.h"

class TDatabasePDG;
namespace Hal {
  class CompressionMap;
  class Package;
  class McEvent;
  class ComplexEvent;
  class SmearedEvent;

  /**
   * Abstract class for storing events. It contains representation of basic
   * paramters, and Track array. \warning You should not use base constructor
   * in analysis but construtor with TString parameter In this constructor yous
   * should specify type of tracks in this event.
   *
   *  Currently all
   * classes work in folllowing way: Event-derived classes is basic class that
   * store most important inforrmations. Getters/setters here are usually inlined
   * to improve performance (crutial if analysis call getters frequently).
   * Event also  might contains so called EventInterface .
   * EventInterface based classes are used to store and acces "real event" in
   * 'oryginal structure" from tree. Event interface is always present in "current
   * event". If you don;t want to store event interface in buffered events you can
   * call "DisableSource". In such case only data from Event-based events are
   * stored in memory. Another option of compression is calling Compress() method,
   * in such case only tracks that passed cuts  are stored..
   * @see EventInterface
   */
  class Event : public TNamed {
  private:
    friend class SmearedEvent;
    friend class ComplexEvent;
    friend class Track;
    std::vector<TClonesArray*> fHiddenInfo;
    std::vector<Int_t> fHiddenInfoCount;

  protected:
    enum EHiddenInfoIndex { kV0 = 0, kXi = 1 };
    TDatabasePDG* fPDG;  //!
    TClonesArray* fTracks;
    TLorentzVector* fVertex;
    Double_t fPhi, fPhiError;
    Int_t fEventId;
    Int_t fTotalTracksNo;
    Int_t fMultiplicity;
    /**
     *
     * @param pdg
     * @return charge of particle
     */
    Double_t CalculateCharge(Int_t pdg) const;
    /**
     * set total V0s to zero
     */
    void ResetHiddenInfoCounter();
    /**
     * copy into this event and source (if needed)
     * @param event event to copy
     */
    void CopyData(Event* event);
    /**
     * copy into this and compress event and source (if needed)
     * @param event event to copy
     * @param map map of tracks to copy
     * @param map_ids map to convert old ID's into new
     * @param map_size size of map
     */
    void CopyCompress(Event* event, const CompressionMap& map);
    /**
     * compress given clones array
     * @param array array of clones to compress
     * @param map_size size of map
     */
    void Compress(TClonesArray* array, const CompressionMap& map);
    /**
     * clear hidden info
     * @param opt
     */
    void ClearHiddenInfo(TString opt = "");
    /**
     * copy hidden info's
     * @param other
     */
    void CopyHiddenInfo(const Event* other);
    /**
     * copy only track data from "event" into this
     * @param event event to copy
     */
    virtual void ShallowCopyTracks(Event* event);
    /**
     * copy only track data from "event" into this
     * @param event event to copy
     * @param compression map
     */
    virtual void ShallowCopyCompressTracks(Event* event, const CompressionMap& map);
    /**
     * copy only event data from "event" into this
     * @param event event to copy
     */
    virtual void ShallowCopyEvent(Event* event);
    /**
     *
     * @param n number of branches, names of branches
     * @return true if all branches are present in tree
     */
    [[deprecated("Use CheckBranches({std::initializer_list}) instead.")]] Bool_t CheckBranches(Int_t n...) const;
    /**
     *
     * @param list of branches to check
     * @return true if all branches are present in tree
     */
    Bool_t CheckBranches(std::initializer_list<TString> list) const;
    /**
     * enables hidden info and increase the counter
     * @param info
     * @return index of hidden ifo
     */
    Int_t EnableHiddenInfo(Int_t info);
    /**
     * constructor used by derived classes
     * @param track_class name of track class, e.g. if you have MagicEvent
     * class with MagicTrack  your constructor should look like
     * MagicEvent():Event("MagicTrack"){... .
     * @param hidden -names of hidden classes - note 0 and 1 corresponds to v0 and xi tracks respectively
     */
    Event(TString track_class, std::vector<TString> hidden = {"Hal::V0Track", "Hal::XiTrack"});

  public:
    /**
     * default constructor - should no be used
     */
    Event();
    /**
     * copy c-tor
     * @param other
     */
    Event(const Event& other);
    /**
     * prevent simple assignement
     * @param
     * @return
     */
    Event& operator=(const Event&) = delete;
    /**
     * make copy of event into this object, if map is specifed then build
     * "minievent"
     * @param event event to copy (will be the same class)
     * @param map map of tracks
     * @param map_size - map size
     */
    void Build(Event* event, const CompressionMap& map);
    /**
     * make copy of event into this object, if map is specifed then build
     * "minievent"
     * @param event event to copy (will be the same class)
     * @param map map of tracks
     * @param map_size - map size
     */
    void Build(Event* event);
    /**
     * creates "compressed event" by removing tracks that are not present in map
     * @param map map that contains indexes of tracks that should be copied
     * @param map_size size of this map
     */
    void Compress(const CompressionMap& map);
    /**
     *  update fields by using "source event", it's better to implement this
     * method due to improve performance. In such case you can use directly
     * getters/setters from oryginal structure instead of calling virtual methods
     * from EventInterface
     * @param interface - interface to event stored in tree
     */
    virtual void Update(EventInterface* interface);
    /**
     * used for clear (usually track array)
     * @param opt option of Clear
     */
    virtual void Clear(Option_t* opt = " ");
    /**
     * set new eventID
     * @param newID
     */
    inline void SetEventID(Int_t newID) { fEventId = newID; }
    /**
     *  set event reaction plane with error
     *  @param phi rection plane
     *  @param phi_error reaction plane error
     *  */
    inline void SetPhi(Double_t phi, Double_t phi_error = 0) {
      fPhi      = phi;
      fPhiError = phi_error;
    };
    /**
     * rotate this event
     * @param phi rotation angle
     */
    virtual void RotateZ(Double_t phi);
    /**
     * print basic info about event
     **/
    virtual void Print(Option_t* opt = "") const;
    /**
     * fill fake track with track data
     * @param i position of track in track array
     */
    inline Track* GetTrack(Int_t i) const { return (Track*) fTracks->UncheckedAt(i); };
    /**
     *
     * @return newly added track
     */
    Track* AddTrack();
    /**
     *
     * @return true if needed branches exist in tree
     */
    virtual Bool_t ExistInTree() const { return kFALSE; };
    /**
     * check if this buffered and "non-buffered" format are compatible
     * this function should be reimplemented only if user want to copy data from
     * other format
     * @param buffered return true if formats are compatible
     * @return
     */
    virtual Bool_t IsCompatible(const Event* non_buffered) const;
    /**
     *
     * @return event number
     */
    inline Int_t GetEventID() const { return fEventId; };
    /**
     *
     * @return total number of tracks STORED in event
     */
    inline Int_t GetTotalTrackNo() const { return fTotalTracksNo; };
    /**
     *
     * @return total number of STORED V0
     */
    inline Int_t GetTotalV0No() const { return fHiddenInfoCount[EHiddenInfoIndex::kV0]; };
    /**
     *
     * @return multiplicity of event
     */
    inline Int_t GetMutliplicity() const { return fMultiplicity; }
    /**
     *
     * @return reaction plane angle
     */
    inline Double_t GetPhi() const { return fPhi; };
    /**
     *
     * @return error of reaction plane
     */
    inline Double_t GetPhiError() const { return fPhiError; };
    /**
     *
     * @return vertex position in 4D
     */
    inline TLorentzVector* GetVertex() const { return fVertex; };
    /**
     *
     * @return format type
     */
    virtual EFormatType GetFormatType() const { return EFormatType::kReco; };
    /**
     *
     * @return name of current format, should be reimplemented only if
     * class name doesn't uniquely define format
     */
    virtual TString GetFormatName() const;
    /**
     *
     * @return allocated track compatible with current format
     */
    Track* GetNewTrack() const;
    /**
     *  create interface - original structure of event,  by allocating memory
     *
     *  **/
    virtual EventInterface* CreateInterface() const = 0;
    /**
     * return track property by ID, this should be positive number larger than 200 (for ID outside of framework)
     * @param fieldID
     * @return
     */
    virtual Float_t GetFieldVal(Int_t fieldID) const;
    /**
     * return name of the track property by ID
     * @param fieldID
     * @return
     */
    virtual TString GetFieldName(Int_t fieldID) const;
    /**
     *
     * @return pointer to hidden info
     */
    inline TClonesArray* GetHiddenInfo(Int_t index) const { return fHiddenInfo[index]; };
    /**
     * default destructor
     */
    virtual ~Event();
    /*******************************************************************************************************************************
     * functions below that are rarely used and used rather should not overwrite them
     ******************************************************************************************************************************/
    /**
     * copy settings of this event - but not values stored!
     * @param event
     */
    virtual void CopyHiddenSettings(const Event* /*event*/) {};
    /**
     * boost this event and all tracks inside
     * @param vx
     * @param vy
     * @param vz
     */
    virtual void Boost(Double_t vx, Double_t vy, Double_t vz);
    /**
     * for allocation event should be reimpleneted only if default constructor +
     * CopyHiddenVariabels is not enough to create complete empty new event
     * @return new object of this class
     * for SetFormat()
     */
    virtual Event* GetNewEvent() const;
    /**
     *
     * @return maximum number of expected links, used by memory map manager to get fast links
     */
    virtual Int_t GetMaxExpectedLinks() const { return 10; }
    /**
     * this function should be reimplemented only if hidden settings are used -
     * the settings that are used during calculation of event properties
     * @return true if this format have some hidden settings that doesn't depend
     * on data stored in tree
     */
    virtual Bool_t HasHiddenSettings() const { return kTRUE; };
    /**
     * creates report about this event, this should be reimplented only if
     * hidden variables/ additional options are used in event
     * @return
     */
    virtual Package* Report() const;
    ClassDef(Event, 2)
  };
}  // namespace Hal
#endif /* HALEVENT_H_ */
