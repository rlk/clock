## Epoch commands

To determine the time value for a given local date:

    date -j -f "%Y-%m-%d %H:%M:%S" '2026-10-31 12:00:00' +%s

Or UTC:

    date -u -j -f "%Y-%m-%d %H:%M:%S" "2026-10-31 12:00:00" +%s


To determine the local date for a given time value:

    date -r 1793466000

Or UTC:

    date -u -r 1793466000

## Sunrise & Sunset in Oak Park

### UTC
- https://aa.usno.navy.mil/calculated/rstt/oneday?date=2026-10-31&lat=41.885&lon=-87.784&label=&tz=0.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data

### UTC-5
- https://aa.usno.navy.mil/calculated/rstt/oneday?date=2026-10-14&lat=41.885&lon=-87.784&label=&tz=5.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data
- https://aa.usno.navy.mil/calculated/rstt/oneday?date=2026-10-30&lat=41.885&lon=-87.784&label=&tz=5.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data
- https://aa.usno.navy.mil/calculated/rstt/oneday?date=2026-10-31&lat=41.885&lon=-87.784&label=&tz=5.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data
- https://aa.usno.navy.mil/calculated/rstt/oneday?date=2026-11-01&lat=41.885&lon=-87.784&label=&tz=6.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data

## Equinox & Solstice

- https://aa.usno.navy.mil/calculated/seasons?year=2026&tz=0.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data
- https://aa.usno.navy.mil/calculated/seasons?year=2005&tz=0.00&tz_sign=-1&tz_label=false&dst=false&submit=Get+Data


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

...
Feb 26 shows J2000
Feb 27 works
...
Mar 21 works
Mar 22 sunrise is almost yesterday's sunset
...
Aug 29 sunrise is almost yesterday's sunset
Aug 30 works
...
Nov 6 works
Nov 7 shows J2000
...
