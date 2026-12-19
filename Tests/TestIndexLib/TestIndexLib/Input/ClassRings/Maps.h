#ifndef __MAPS_H__
#define __MAPS_H__


#define TILE_GRID_COUNTED	int	Counted(void);


//A tile's place in a grid.
struct STile
{
	int		x;
	int		y;
};


//Design page: Docs/maps.md
//A grid of tiles.
class CTileGrid
{
protected:
	STile*	mpsTiles;
	int		miCount;		//How many.

public:
	void	Init(int iCount);
	int		Count(void) const { return miCount; }
	bool	Place(int x,
				  int y);

private:
	void	Clear(void);
	TILE_GRID_COUNTED
};


#endif // __MAPS_H__
