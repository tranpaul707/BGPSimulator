#pragma once
#include <vector>
#include <unordered_map>
#include <string>

struct ASGraph {
	private:
	    std::vector<std::vector<int>> providers_; /* the providers given ith customer */
	    std::vector<std::vector<int>> customers_; /* the customers given ith provider */
	    std::vector<std::vector<int>> peers_; /* Nodes that share edges but aren't providers or customers */
	    unordered_map<int,int> asn_to_index_; /* Returns index from ASNode */
	    vector<int> index_to_asn_; /* Return ASNode from index */

	public:
	    /* Constructor */
	    ASGraph() = default;
	    /* Destructor not needed, vector handles its own dynamic memory */
	
	    /* Public Methods for Vector Usage */
	    int add_asn(int asn){
		    auto it = asn_to_index_.find(asn);
	
		    if (it != asn_to_index_.end()){
			    return it->second;
		    }
	
		    int idx = asn_to_index.size();
		    asn_to_index_[asn] = idx;
		    index_to_asn_.push_back(asn);
	
		    providers_.push_back({});
		    customers_.push_back({});
		    peers_.push_back({});
	
		    return idx;
	    }
		

	    void add_edge(int u, int v, int rel){
		    if (rel == -1){
			    providers_[u].push_back(v);
			    customers_[v].push_back(u);
		    }	    
	
		    else if (rel == 1){
			    customers_[u].push_back(v);
			    providers_[v].push_back(u);
		    }	
	 	    
		    else if (rel == 0){
			    peers_[u].push_back(v);
			    peers_[v].push_back(u);
		    }
	    }
	    
	    void reserve(size_t n){
		    providers_.reserve(n);
		    customers_.reserve(n);
		    peers_.reserve(n);
	    }
};
