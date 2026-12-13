## Epoch commands

To determine the time value for a given local date:

    date -j -f "%Y-%m-%d %H:%M:%S" '2026-10-31 12:00:00' +%s

Or UTC:

    date -u -j -f "%Y-%m-%d %H:%M:%S" "2026-10-31 12:00:00" +%s


To determine the local date for a given time value:

    date -r 1793466000

Or UTC:

    date -u -r 1793466000

## Serial commands

    stty -f /dev/cu.usbmodem101 115200 raw -echo -crtscts -ixon -ixoff -hupcl
    date +%s > /dev/cu.usbmodem101


## Sunrise & Sunset in Oak Park

### UTC
- https://aa.usno.navy.mil/calculated/rstt/oneday?date=2026-10-31&lat=41.885&lon=-87.784&label=&tz=0.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data

### UTC-5
- https://aa.usno.navy.mil/calculated/rstt/oneday?date=2026-10-14&lat=41.885&lon=-87.784&label=&tz=5.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data
- https://aa.usno.navy.mil/calculated/rstt/oneday?date=2026-10-30&lat=41.885&lon=-87.784&label=&tz=5.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data
- https://aa.usno.navy.mil/calculated/rstt/oneday?date=2026-10-31&lat=41.885&lon=-87.784&label=&tz=5.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data
- https://aa.usno.navy.mil/calculated/rstt/oneday?date=2026-11-01&lat=41.885&lon=-87.784&label=&tz=6.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data

## Equinox & Solstice

### UTC

- https://aa.usno.navy.mil/calculated/seasons?year=2026&tz=0.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data
- https://aa.usno.navy.mil/calculated/seasons?year=2005&tz=0.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data

### UTC-5

- https://aa.usno.navy.mil/calculated/seasons?year=2026&tz=5.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data

## Todo

- If current_T changed
    - if current_T is outside the transit bracket
        - calc current_alt at current_T
        - calc transit_alt at current_T
        - calc transit_T at current_T
    - If current_T is outside horizon brackets
        - calc horizons at transit_T
        - calc longitude at current_T (lambda)
    - if current_T is outside season brackets
        - calc seasons

- The brackets must be cached because the calculations can't be trusted while in progress

    00000000001111111111222222222233
    01234567890123456789012345678901
    SUNRISE SEP 22 2014 21 3O 11 CST
        MON SEP 22 2014 21 3O 11 CDT
     SUNSET SEP 22 2014 21 3O 11 CST

    MON SEP 22 2O14 21 3O 11 SUNRISE
    MON SEP 22 2O14 21 3O 11 CDT
    MON SEP 22 2O14 21 3O 11 SUNSET

    MON SEP 22 2O14 21 3O 11 SOLSTIC
    MON SEP 22 2O14 21 3O 11 CDT
    MON SEP 22 2O14 21 3O 11 EQUINOX

    MON  Monday
    TUE Tuesday
    WED Wednesd
    THU  Thursd
    FRI  Friday
    SAT  Saturd
    SUN  Sunday

    SUNR
    SUNS
    SOLS
    EQUI
    PERI
    APHE

    SUNRISE
     SUNSET
    SOLSTIC
    EQUINOX
    PERIHEL
    APHELIO
     RADIUS
      EPOCH
       NEXT
       PREV

Could use Adjust to select
    - a label option (day versus label)
    - a subsecond display
